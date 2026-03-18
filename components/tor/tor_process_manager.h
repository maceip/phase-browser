#ifndef TOR_PROCESS_MANAGER_H_
#define TOR_PROCESS_MANAGER_H_

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

#include "base/files/file_path.h"
#include "base/memory/weak_ptr.h"
#include "base/process/process.h"
#include "base/synchronization/lock.h"
#include "components/sovereignty/sovereignty_log.h"

namespace tor {

// Manages the Tor client as a supervised child process.
//
// Launches tor with a generated torrc, monitors via the control port for
// bootstrap progress, and restarts automatically on unexpected exit.
//
// Thread safety: Start()/Stop() are called from the thread pool.
// Accessors (is_running, socks_port, pid) are thread-safe.
class TorProcessManager {
 public:
  struct Config {
    Config();
    Config(Config&&);
    Config& operator=(Config&&);
    ~Config();

    base::FilePath data_dir;
    base::FilePath tor_binary_path;
    uint16_t socks_port = 9050;
    uint16_t control_port = 0;  // 0 = auto-assign
  };

  using ReadyCallback = std::function<void(bool success)>;
  using BootstrapProgressCallback = std::function<void(int percent)>;
  using DiagnosticCallback = std::function<void(
      sovereignty::LogLevel level,
      const std::string& message,
      bool include_stack)>;

  explicit TorProcessManager(Config config);
  ~TorProcessManager();

  TorProcessManager(const TorProcessManager&) = delete;
  TorProcessManager& operator=(const TorProcessManager&) = delete;

  // Starts Tor. Blocks the calling thread while waiting for bootstrap.
  // Call from a background thread. Invokes callback on completion.
  void Start(ReadyCallback callback);
  void Stop();

  bool is_running() const { return running_.load(); }
  uint16_t socks_port() const { return config_.socks_port; }
  uint16_t control_port() const;
  base::ProcessId pid() const;

  void set_bootstrap_callback(BootstrapProgressCallback cb) {
    bootstrap_cb_ = std::move(cb);
  }
  void set_diagnostic_callback(DiagnosticCallback cb) {
    diagnostic_cb_ = std::move(cb);
  }

  base::WeakPtr<TorProcessManager> GetWeakPtr() {
    return weak_factory_.GetWeakPtr();
  }

 private:
  Config config_;
  std::atomic<bool> running_{false};
  std::atomic<bool> watchdog_active_{false};
  mutable base::Lock process_lock_;
  base::Process process_ GUARDED_BY(process_lock_);
  uint16_t actual_control_port_ = 0;
  BootstrapProgressCallback bootstrap_cb_;
  DiagnosticCallback diagnostic_cb_;

  // Writes torrc into the data directory.
  base::FilePath WriteTorrc();

  // Launches the Tor child process.
  bool LaunchTorProcess(const base::FilePath& torrc_path);

  // Reads the control port from the control_port file written by Tor.
  bool ReadControlPort();

  // Uses the control port to wait for BOOTSTRAP 100%.
  bool WaitForBootstrap();

  // Full startup sequence: write torrc, launch, wait for bootstrap.
  bool StartAndWaitForProxy();

  // Returns true if the child process has exited.
  bool HasProcessExited();

  // Watchdog loop that restarts Tor if the process exits.
  void WatchdogLoop();

  base::WeakPtrFactory<TorProcessManager> weak_factory_{this};
};

}  // namespace tor

#endif  // TOR_PROCESS_MANAGER_H_
