#include "tor_process_manager.h"
#include "tor_control_util.h"

#include <cstring>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/logging.h"
#include "base/path_service.h"
#include "base/process/launch.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/task/thread_pool.h"
#include "base/threading/platform_thread.h"
#include "base/time/time.h"
#include "build/build_config.h"

#if BUILDFLAG(IS_WIN)
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {

#if BUILDFLAG(IS_WIN)
using SocketFd = SOCKET;
constexpr SocketFd kInvalidSocket = INVALID_SOCKET;
void CloseSocket(SocketFd fd) { closesocket(fd); }
#else
using SocketFd = int;
constexpr SocketFd kInvalidSocket = -1;
void CloseSocket(SocketFd fd) { close(fd); }
#endif

base::FilePath DefaultTorBinaryPath() {
#if BUILDFLAG(IS_ANDROID)
  // On Android, native executables are packaged as .so files in the native
  // library directory. Use DIR_MODULE which maps to nativeLibraryDir.
  base::FilePath lib_dir;
  if (!base::PathService::Get(base::DIR_MODULE, &lib_dir)) {
    return base::FilePath(FILE_PATH_LITERAL("libtor.so"));
  }
  return lib_dir.Append(FILE_PATH_LITERAL("libtor.so"));
#else
  base::FilePath exe_dir;
  if (!base::PathService::Get(base::DIR_EXE, &exe_dir)) {
#if BUILDFLAG(IS_WIN)
    return base::FilePath(FILE_PATH_LITERAL("tor.exe"));
#else
    return base::FilePath(FILE_PATH_LITERAL("tor"));
#endif
  }
#if BUILDFLAG(IS_WIN)
  return exe_dir.Append(FILE_PATH_LITERAL("tor.exe"));
#else
  return exe_dir.Append(FILE_PATH_LITERAL("tor"));
#endif
#endif  // BUILDFLAG(IS_ANDROID)
}

// Simple TCP connect to check if a port is listening.
bool TcpConnect(uint16_t port) {
  SocketFd fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd == kInvalidSocket) return false;

  struct sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

  bool ok = connect(fd, reinterpret_cast<struct sockaddr*>(&addr),
                    sizeof(addr)) == 0;
  CloseSocket(fd);
  return ok;
}

std::string ReadFileTail(const base::FilePath& path, size_t max_bytes) {
  std::string contents;
  if (!base::ReadFileToString(path, &contents)) {
    return std::string();
  }
  if (contents.size() <= max_bytes) {
    return contents;
  }
  return contents.substr(contents.size() - max_bytes);
}

// Simple synchronous control port command.
// Connects, authenticates with cookie, sends command, reads response.

void LogTorInfo(tor::TorProcessManager::DiagnosticCallback& callback,
                const std::string& message) {
  if (callback) {
    callback(sovereignty::LogLevel::kInfo, message, false);
  }
}

void LogTorWarn(tor::TorProcessManager::DiagnosticCallback& callback,
                const std::string& message) {
  if (callback) {
    callback(sovereignty::LogLevel::kWarning, message, false);
  }
}

void LogTorError(tor::TorProcessManager::DiagnosticCallback& callback,
                 const std::string& message) {
  if (callback) {
    callback(sovereignty::LogLevel::kError, message, true);
  }
}

}  // namespace

namespace tor {

TorProcessManager::Config::Config() = default;
TorProcessManager::Config::Config(Config&&) = default;
TorProcessManager::Config& TorProcessManager::Config::operator=(Config&&) = default;
TorProcessManager::Config::~Config() = default;

TorProcessManager::TorProcessManager(Config config)
    : config_(std::move(config)) {}

TorProcessManager::~TorProcessManager() {
  watchdog_active_.store(false);
  Stop();
}

void TorProcessManager::Start(ReadyCallback callback) {
  LogTorInfo(diagnostic_cb_, "TorProcessManager::Start entered");
  if (running_.load()) {
    LOG(WARNING) << "TorProcessManager::Start called while already running";
    LogTorWarn(diagnostic_cb_, "TorProcessManager::Start called while already running");
    if (callback) callback(true);
    return;
  }

  if (!StartAndWaitForProxy()) {
    LogTorError(diagnostic_cb_, "TorProcessManager failed to start proxy");
    if (callback) callback(false);
    return;
  }

  if (callback) callback(true);

  // Start watchdog using weak pointer for safety.
  watchdog_active_.store(true);
  base::WeakPtr<TorProcessManager> weak_this = weak_factory_.GetWeakPtr();
  base::ThreadPool::PostTask(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::BEST_EFFORT},
      base::BindOnce(
          [](base::WeakPtr<TorProcessManager> weak_mgr) {
            // The weak pointer check must happen on the sequence that
            // created it, but we're on a thread pool thread. We use the
            // atomic watchdog_active_ flag for the actual control flow
            // and rely on the destructor setting it false.
            if (!weak_mgr) return;
            weak_mgr->WatchdogLoop();
          },
          weak_this));
}

void TorProcessManager::Stop() {
  LogTorInfo(diagnostic_cb_, "TorProcessManager::Stop entered");
  watchdog_active_.store(false);
  running_.store(false);
  base::AutoLock lock(process_lock_);
  if (process_.IsValid()) {
    process_.Terminate(/*exit_code=*/0, /*wait=*/false);
    process_.Close();
  }
}

uint16_t TorProcessManager::control_port() const {
  return actual_control_port_;
}

base::ProcessId TorProcessManager::pid() const {
  base::AutoLock lock(process_lock_);
  if (!process_.IsValid()) return base::kNullProcessId;
  return process_.Pid();
}

base::FilePath TorProcessManager::WriteTorrc() {
  LogTorInfo(diagnostic_cb_, "Writing torrc for Tor process");
  std::string torrc;
  torrc += "DataDirectory " + config_.data_dir.AsUTF8Unsafe() + "\n";
  torrc += "ClientOnly 1\n";
  torrc += "SocksPort " + base::NumberToString(config_.socks_port) + "\n";

  // Control port with cookie auth for programmatic access.
  if (config_.control_port == 0) {
    torrc += "ControlPort auto\n";
  } else {
    torrc += "ControlPort " + base::NumberToString(config_.control_port) + "\n";
  }
  torrc += "CookieAuthentication 1\n";

  // Write control port to file so we can read it.
  base::FilePath control_port_file =
      config_.data_dir.Append(FILE_PATH_LITERAL("control_port"));
  torrc += "ControlPortWriteToFile " + control_port_file.AsUTF8Unsafe() + "\n";

  // Log to stderr first so errors appear in logcat/console even if
  // tor crashes before opening the log file.
  torrc += "Log notice stderr\n";
  torrc += "Log notice file " +
           config_.data_dir.Append(FILE_PATH_LITERAL("tor.log")).AsUTF8Unsafe() +
           "\n";

  base::FilePath torrc_path =
      config_.data_dir.Append(FILE_PATH_LITERAL("torrc"));

  if (!base::WriteFile(torrc_path, torrc)) {
    LOG(ERROR) << "Failed to write torrc to " << torrc_path.value();
    LogTorError(diagnostic_cb_,
                "Failed to write torrc to " + torrc_path.AsUTF8Unsafe());
    return {};
  }

  LOG(INFO) << "Wrote torrc: " << torrc_path.value();
  return torrc_path;
}

bool TorProcessManager::LaunchTorProcess(const base::FilePath& torrc_path) {
  const base::FilePath program = config_.tor_binary_path.empty()
                                     ? DefaultTorBinaryPath()
                                     : config_.tor_binary_path;
  LogTorInfo(diagnostic_cb_,
             "Preparing to launch Tor binary " + program.AsUTF8Unsafe());
  if (!base::PathExists(program)) {
    LogTorError(diagnostic_cb_,
                "Tor binary is missing at " + program.AsUTF8Unsafe());
    return false;
  }

  LogTorInfo(diagnostic_cb_,
             "Launching Tor process with torrc " + torrc_path.AsUTF8Unsafe());
  base::CommandLine cmd(program);
  cmd.AppendArg("-f");
  cmd.AppendArgPath(torrc_path);

  base::LaunchOptions options;
  options.current_directory = config_.data_dir;
#if BUILDFLAG(IS_WIN)
  options.start_hidden = true;
#endif

  base::Process process = base::LaunchProcess(cmd, options);
  if (!process.IsValid()) {
    LOG(ERROR) << "TorProcessManager: failed to launch Tor: "
               << cmd.GetProgram().AsUTF8Unsafe();
    LogTorError(diagnostic_cb_,
                "Failed to launch Tor binary " + cmd.GetProgram().AsUTF8Unsafe());
    return false;
  }

  LOG(INFO) << "TorProcessManager: launched Tor pid=" << process.Pid();
  LogTorInfo(diagnostic_cb_,
             "Tor process launched with pid " + base::NumberToString(process.Pid()));
  base::AutoLock lock(process_lock_);
  process_ = std::move(process);
  return true;
}

bool TorProcessManager::ReadControlPort() {
  base::FilePath control_port_file =
      config_.data_dir.Append(FILE_PATH_LITERAL("control_port"));

  std::string contents;
  if (!base::ReadFileToString(control_port_file, &contents)) {
    return false;
  }

  // File contains "PORT=127.0.0.1:NNNNN\n"
  base::TrimWhitespaceASCII(contents, base::TRIM_ALL, &contents);
  size_t colon = contents.rfind(':');
  if (colon == std::string::npos) return false;

  int port = 0;
  if (!base::StringToInt(contents.substr(colon + 1), &port) || port <= 0) {
    return false;
  }
  actual_control_port_ = static_cast<uint16_t>(port);
  return true;
}

bool TorProcessManager::WaitForBootstrap() {
  LogTorInfo(diagnostic_cb_, "Waiting for Tor bootstrap");
  base::FilePath cookie_path =
      config_.data_dir.Append(FILE_PATH_LITERAL("control_auth_cookie"));

  constexpr int kMaxAttempts = 120;
  constexpr base::TimeDelta kPollInterval = base::Seconds(1);

  for (int i = 0; i < kMaxAttempts; ++i) {
    base::PlatformThread::Sleep(kPollInterval);

    if (i > 1 && HasProcessExited()) {
      LOG(ERROR) << "TorProcessManager: Tor process exited prematurely";
      LogTorError(diagnostic_cb_, "Tor process exited before bootstrap completed");
      const std::string log_tail = ReadFileTail(
          config_.data_dir.Append(FILE_PATH_LITERAL("tor.log")), 4096);
      if (!log_tail.empty()) {
        LogTorError(diagnostic_cb_, "Tor log tail:\n" + log_tail);
      }
      return false;
    }

    // Try to read control port file (Tor writes it once ready).
    if (actual_control_port_ == 0 && !ReadControlPort()) {
      continue;
    }

    // Query bootstrap status via control port.
    std::string response = tor::SendControlCommand(
        actual_control_port_, cookie_path,
        "GETINFO status/bootstrap-phase");

    if (response.empty()) {
      // Control port not ready yet, fall back to SOCKS check.
      if (TcpConnect(config_.socks_port)) {
        running_.store(true);
        LOG(INFO) << "Tor SOCKS5 proxy ready on 127.0.0.1:"
                  << config_.socks_port;
        LogTorInfo(diagnostic_cb_,
                   "Tor SOCKS5 proxy became reachable on 127.0.0.1:" +
                       base::NumberToString(config_.socks_port));
        return true;
      }
      continue;
    }

    // Parse bootstrap progress: "BOOTSTRAP PROGRESS=NN ..."
    size_t progress_pos = response.find("PROGRESS=");
    if (progress_pos != std::string::npos) {
      int progress = 0;
      base::StringToInt(
          response.substr(progress_pos + 9,
                          response.find(' ', progress_pos + 9) -
                              (progress_pos + 9)),
          &progress);

      if (bootstrap_cb_) bootstrap_cb_(progress);

      if (progress >= 100) {
        running_.store(true);
        LOG(INFO) << "Tor bootstrapped 100%, SOCKS5 on 127.0.0.1:"
                  << config_.socks_port
                  << ", control on port " << actual_control_port_;
        LogTorInfo(diagnostic_cb_,
                   "Tor bootstrapped 100% with SOCKS port " +
                       base::NumberToString(config_.socks_port) +
                       " and control port " +
                       base::NumberToString(actual_control_port_));
        return true;
      }
    }
  }

  LOG(ERROR) << "Timed out waiting for Tor bootstrap";
  LogTorError(diagnostic_cb_, "Timed out waiting for Tor bootstrap");
  const std::string log_tail =
      ReadFileTail(config_.data_dir.Append(FILE_PATH_LITERAL("tor.log")), 4096);
  if (!log_tail.empty()) {
    LogTorError(diagnostic_cb_, "Tor log tail after bootstrap timeout:\n" + log_tail);
  }
  Stop();
  return false;
}

bool TorProcessManager::StartAndWaitForProxy() {
  LogTorInfo(diagnostic_cb_, "Starting Tor proxy setup");
  if (!base::CreateDirectory(config_.data_dir)) {
    LOG(ERROR) << "Failed to create Tor data directory: "
               << config_.data_dir.value();
    LogTorError(diagnostic_cb_,
                "Failed to create Tor data directory " +
                    config_.data_dir.AsUTF8Unsafe());
    return false;
  }

  // Clean stale control port file.
  base::FilePath control_port_file =
      config_.data_dir.Append(FILE_PATH_LITERAL("control_port"));
  base::DeleteFile(control_port_file);
  actual_control_port_ = 0;

  base::FilePath torrc_path = WriteTorrc();
  if (torrc_path.empty()) return false;

  if (!LaunchTorProcess(torrc_path)) return false;

  return WaitForBootstrap();
}

bool TorProcessManager::HasProcessExited() {
  base::AutoLock lock(process_lock_);
  if (!process_.IsValid()) return true;
  int exit_code = 0;
  if (!process_.WaitForExitWithTimeout(base::Seconds(0), &exit_code)) {
    return false;
  }
  LOG(WARNING) << "TorProcessManager: Tor exited with code " << exit_code;
  LogTorWarn(diagnostic_cb_,
             "Tor process exited with code " + base::NumberToString(exit_code));
  const std::string log_tail =
      ReadFileTail(config_.data_dir.Append(FILE_PATH_LITERAL("tor.log")), 4096);
  if (!log_tail.empty()) {
    LogTorError(diagnostic_cb_, "Tor log tail after exit:\n" + log_tail);
  }
  process_.Close();
  return true;
}

void TorProcessManager::WatchdogLoop() {
  LOG(INFO) << "TorProcessManager watchdog started";
  LogTorInfo(diagnostic_cb_, "Tor watchdog loop started");

  while (watchdog_active_.load()) {
    base::PlatformThread::Sleep(base::Seconds(5));

    if (!watchdog_active_.load()) break;
    if (!HasProcessExited()) continue;

    LOG(WARNING) << "TorProcessManager watchdog: Tor exited, restarting";
    LogTorWarn(diagnostic_cb_, "Tor watchdog detected exit and is restarting Tor");
    running_.store(false);

    base::PlatformThread::Sleep(base::Seconds(2));
    if (!watchdog_active_.load()) break;

    if (StartAndWaitForProxy()) {
      LOG(INFO) << "TorProcessManager watchdog: restarted on port "
                << config_.socks_port;
      LogTorInfo(diagnostic_cb_,
                 "Tor watchdog restarted process on port " +
                     base::NumberToString(config_.socks_port));
    } else {
      LOG(ERROR) << "TorProcessManager watchdog: restart failed, retrying "
                    "in 30s";
      LogTorError(diagnostic_cb_, "Tor watchdog restart failed");
      for (int i = 0; i < 6 && watchdog_active_.load(); ++i) {
        base::PlatformThread::Sleep(base::Seconds(5));
      }
    }
  }

  LOG(INFO) << "TorProcessManager watchdog stopped";
  LogTorInfo(diagnostic_cb_, "Tor watchdog loop stopped");
}

}  // namespace tor
