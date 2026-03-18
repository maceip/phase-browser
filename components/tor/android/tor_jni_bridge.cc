// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "components/tor/android/tor_jni_bridge.h"

#include <sys/socket.h>
#include <unistd.h>

#include "base/android/jni_string.h"
#include "third_party/jni_zero/jni_zero.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/logging.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/thread_pool.h"
#include "content/public/browser/browser_thread.h"

// Tor's public embedding API.
extern "C" {
#include "third_party/tor/src/feature/api/tor_api.h"
}

// Must come after all headers that specialize FromJniType() / ToJniType().
#include "components/tor/tor_jni_headers/TorJniBridge_jni.h"

namespace tor::android {

namespace {

// Singleton. Created on first Start(), destroyed on process exit.
TorInProcess* g_tor_instance = nullptr;

void NotifyBootstrapProgress(int percent) {
  content::GetUIThreadTaskRunner({})->PostTask(
      FROM_HERE,
      base::BindOnce(
          [](int p) {
            JNIEnv* env = jni_zero::AttachCurrentThread();
            Java_TorJniBridge_onBootstrapProgress(env, p);
          },
          percent));
}

void NotifyTorReady(int socks_port, int control_port) {
  content::GetUIThreadTaskRunner({})->PostTask(
      FROM_HERE,
      base::BindOnce(
          [](int sp, int cp) {
            JNIEnv* env = jni_zero::AttachCurrentThread();
            Java_TorJniBridge_onTorReady(env, sp, cp);
          },
          socks_port, control_port));
}

void NotifyTorStopped() {
  content::GetUIThreadTaskRunner({})->PostTask(
      FROM_HERE,
      base::BindOnce([]() {
        JNIEnv* env = jni_zero::AttachCurrentThread();
        Java_TorJniBridge_onTorStopped(env);
      }));
}

void NotifyTorError(const std::string& msg) {
  content::GetUIThreadTaskRunner({})->PostTask(
      FROM_HERE,
      base::BindOnce(
          [](std::string m) {
            JNIEnv* env = jni_zero::AttachCurrentThread();
            Java_TorJniBridge_onTorError(
                env, base::android::ConvertUTF8ToJavaString(env, m));
          },
          msg));
}

}  // namespace

// --- TorInProcess implementation ---

TorInProcess::TorInProcess() = default;

TorInProcess::~TorInProcess() {
  Stop();
}

void TorInProcess::Start(const std::string& data_dir) {
  if (running_.load()) {
    LOG(WARNING) << "TorInProcess::Start called while already running";
    return;
  }

  shutdown_requested_.store(false);

  tor_thread_ = std::make_unique<base::Thread>("TorMain");
  base::Thread::Options opts;
  opts.message_pump_type = base::MessagePumpType::IO;
  tor_thread_->StartWithOptions(std::move(opts));

  tor_thread_->task_runner()->PostTask(
      FROM_HERE,
      base::BindOnce(&TorInProcess::RunTor, base::Unretained(this), data_dir));
}

void TorInProcess::Stop() {
  if (!running_.load()) return;

  shutdown_requested_.store(true);

  // Send SIGNAL SHUTDOWN over the control socket.
  if (control_fd_ >= 0) {
    SendControlCommand("SIGNAL SHUTDOWN\r\n");
  }

  // tor_run_main() should return, allowing the thread to join.
  if (tor_thread_) {
    tor_thread_->Stop();
    tor_thread_.reset();
  }
  if (monitor_thread_) {
    monitor_thread_->Stop();
    monitor_thread_.reset();
  }

  if (control_fd_ >= 0) {
    close(control_fd_);
    control_fd_ = -1;
  }

  running_.store(false);
  socks_port_.store(0);
  control_port_.store(0);
  NotifyTorStopped();
}

void TorInProcess::RunTor(const std::string& data_dir) {
  LOG(INFO) << "TorInProcess: starting in-process Tor, data_dir=" << data_dir;

  // Ensure data directory exists.
  base::FilePath data_path(data_dir);
  if (!base::CreateDirectory(data_path)) {
    NotifyTorError("Failed to create Tor data directory: " + data_dir);
    return;
  }

  tor_main_configuration_t* cfg = tor_main_configuration_new();
  if (!cfg) {
    NotifyTorError("tor_main_configuration_new() failed");
    return;
  }

  // Build argv. Tor will pick a random SOCKS port.
  std::string socks_arg = "auto";
  std::string data_arg = data_dir;

  // We need the strings to outlive tor_run_main().
  const char* argv[] = {
      "tor",
      "--DataDirectory", data_arg.c_str(),
      "--SocksPort", socks_arg.c_str(),
      "--Log", "notice stderr",
      "--DisableNetwork", "0",
      "--__OwningControllerProcess", "",  // Prevent auto-shutdown
  };
  int argc = sizeof(argv) / sizeof(argv[0]);

  if (tor_main_configuration_set_command_line(cfg, argc, const_cast<char**>(argv)) < 0) {
    NotifyTorError("tor_main_configuration_set_command_line() failed");
    tor_main_configuration_free(cfg);
    return;
  }

  // Get control socket for sending commands.
  tor_control_socket_t ctrl = tor_main_configuration_setup_control_socket(cfg);
  if (ctrl == INVALID_TOR_CONTROL_SOCKET) {
    NotifyTorError("tor_main_configuration_setup_control_socket() failed");
    tor_main_configuration_free(cfg);
    return;
  }
  control_fd_ = ctrl;

  running_.store(true);

  // Start bootstrap monitor on a separate thread.
  monitor_thread_ = std::make_unique<base::Thread>("TorMonitor");
  monitor_thread_->Start();
  monitor_thread_->task_runner()->PostTask(
      FROM_HERE,
      base::BindOnce(&TorInProcess::MonitorBootstrap, base::Unretained(this)));

  // This blocks until Tor exits.
  LOG(INFO) << "TorInProcess: calling tor_run_main()";
  int rv = tor_run_main(cfg);
  LOG(INFO) << "TorInProcess: tor_run_main() returned " << rv;

  tor_main_configuration_free(cfg);

  running_.store(false);
  socks_port_.store(0);
  control_port_.store(0);

  if (control_fd_ >= 0) {
    close(control_fd_);
    control_fd_ = -1;
  }

  if (!shutdown_requested_.load()) {
    NotifyTorError("Tor exited unexpectedly with code " +
                   base::NumberToString(rv));
  }
}

void TorInProcess::MonitorBootstrap() {
  // The control socket speaks the Tor control protocol.
  // First, authenticate (owning controller needs no auth).
  if (!SendControlCommand("AUTHENTICATE\r\n")) {
    LOG(ERROR) << "TorInProcess: AUTHENTICATE failed";
    return;
  }

  // Read the auth response.
  char buf[1024];
  ssize_t n = read(control_fd_, buf, sizeof(buf) - 1);
  if (n <= 0) {
    LOG(ERROR) << "TorInProcess: failed to read AUTHENTICATE response";
    return;
  }
  buf[n] = '\0';
  LOG(INFO) << "TorInProcess: AUTHENTICATE response: " << buf;

  // Subscribe to status events.
  if (!SendControlCommand("SETEVENTS STATUS_CLIENT\r\n")) {
    LOG(ERROR) << "TorInProcess: SETEVENTS failed";
    return;
  }
  n = read(control_fd_, buf, sizeof(buf) - 1);
  if (n > 0) {
    buf[n] = '\0';
    LOG(INFO) << "TorInProcess: SETEVENTS response: " << buf;
  }

  // Also get the SOCKS port via GETINFO.
  if (SendControlCommand("GETINFO net/listeners/socks\r\n")) {
    n = read(control_fd_, buf, sizeof(buf) - 1);
    if (n > 0) {
      buf[n] = '\0';
      std::string response(buf, n);
      LOG(INFO) << "TorInProcess: GETINFO socks: " << response;
      // Parse "250-net/listeners/socks=\"127.0.0.1:XXXXX\""
      auto pos = response.find(':');
      if (pos != std::string::npos) {
        auto end = response.find('"', pos);
        if (end == std::string::npos) end = response.find('\r', pos);
        if (end == std::string::npos) end = response.size();
        std::string port_str = response.substr(pos + 1, end - pos - 1);
        int port = 0;
        if (base::StringToInt(port_str, &port) && port > 0) {
          socks_port_.store(static_cast<uint16_t>(port));
        }
      }
    }
  }

  // Read events until shutdown.
  while (running_.load() && !shutdown_requested_.load()) {
    n = read(control_fd_, buf, sizeof(buf) - 1);
    if (n <= 0) break;
    buf[n] = '\0';
    std::string event(buf, n);

    // Parse bootstrap progress: "650 STATUS_CLIENT ... BOOTSTRAP PROGRESS=XX"
    auto prog_pos = event.find("PROGRESS=");
    if (prog_pos != std::string::npos) {
      std::string pct_str = event.substr(prog_pos + 9, 3);
      // Trim non-digits.
      std::string digits;
      for (char c : pct_str) {
        if (c >= '0' && c <= '9') digits += c;
      }
      int pct = 0;
      if (base::StringToInt(digits, &pct)) {
        NotifyBootstrapProgress(pct);
        if (pct >= 100) {
          // Re-query SOCKS port now that Tor is fully up.
          if (SendControlCommand("GETINFO net/listeners/socks\r\n")) {
            ssize_t n2 = read(control_fd_, buf, sizeof(buf) - 1);
            if (n2 > 0) {
              buf[n2] = '\0';
              std::string resp(buf, n2);
              auto p = resp.find(':');
              if (p != std::string::npos) {
                auto e = resp.find('"', p);
                if (e == std::string::npos) e = resp.find('\r', p);
                if (e == std::string::npos) e = resp.size();
                std::string ps = resp.substr(p + 1, e - p - 1);
                int port = 0;
                if (base::StringToInt(ps, &port) && port > 0) {
                  socks_port_.store(static_cast<uint16_t>(port));
                }
              }
            }
          }
          NotifyTorReady(socks_port_.load(), 0);
        }
      }
    }
  }
}

bool TorInProcess::SendControlCommand(const std::string& cmd) {
  if (control_fd_ < 0) return false;
  ssize_t written = write(control_fd_, cmd.data(), cmd.size());
  return written == static_cast<ssize_t>(cmd.size());
}

// --- JNI entry points ---

static void JNI_TorJniBridge_Start(JNIEnv* env,
                                    const jni_zero::JavaParamRef<jstring>& j_data_dir) {
  std::string data_dir = base::android::ConvertJavaStringToUTF8(env, j_data_dir);
  if (!g_tor_instance) {
    g_tor_instance = new TorInProcess();
  }
  g_tor_instance->Start(data_dir);
}

static void JNI_TorJniBridge_Stop(JNIEnv* env) {
  if (g_tor_instance) {
    g_tor_instance->Stop();
  }
}

static jboolean JNI_TorJniBridge_IsRunning(JNIEnv* env) {
  return g_tor_instance ? g_tor_instance->is_running() : false;
}

static jint JNI_TorJniBridge_GetSocksPort(JNIEnv* env) {
  return g_tor_instance ? g_tor_instance->socks_port() : 0;
}

static jni_zero::ScopedJavaLocalRef<jstring> JNI_TorJniBridge_GetVersion(JNIEnv* env) {
  const char* version = tor_api_get_provider_version();
  return base::android::ConvertUTF8ToJavaString(env, version ? version : "unknown");
}

DEFINE_JNI(TorJniBridge)

}  // namespace tor::android
