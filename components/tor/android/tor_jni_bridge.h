// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef COMPONENTS_TOR_ANDROID_TOR_JNI_BRIDGE_H_
#define COMPONENTS_TOR_ANDROID_TOR_JNI_BRIDGE_H_

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

#include "base/threading/thread.h"

namespace tor::android {

// Manages an in-process Tor instance via the tor_api.h embedding API.
// tor_run_main() blocks, so it runs on a dedicated base::Thread.
// Control commands go over a socketpair from
// tor_main_configuration_setup_control_socket().
class TorInProcess {
 public:
  TorInProcess();
  ~TorInProcess();

  TorInProcess(const TorInProcess&) = delete;
  TorInProcess& operator=(const TorInProcess&) = delete;

  void Start(const std::string& data_dir);
  void Stop();

  bool is_running() const { return running_.load(); }
  uint16_t socks_port() const { return socks_port_.load(); }
  uint16_t control_port() const { return control_port_.load(); }

 private:
  // Runs on tor_thread_. Blocks until Tor exits.
  void RunTor(const std::string& data_dir);

  // Reads bootstrap progress from control socket, fires callbacks.
  void MonitorBootstrap();

  // Sends a command over the control socket.
  bool SendControlCommand(const std::string& cmd);

  std::unique_ptr<base::Thread> tor_thread_;
  std::unique_ptr<base::Thread> monitor_thread_;

  std::atomic<bool> running_{false};
  std::atomic<bool> shutdown_requested_{false};
  std::atomic<uint16_t> socks_port_{0};
  std::atomic<uint16_t> control_port_{0};

  // Control socket fd (our end of the socketpair).
  int control_fd_ = -1;
};

}  // namespace tor::android

#endif  // COMPONENTS_TOR_ANDROID_TOR_JNI_BRIDGE_H_
