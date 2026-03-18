#ifndef TOR_HIDDEN_SERVICE_MANAGER_H_
#define TOR_HIDDEN_SERVICE_MANAGER_H_

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "base/files/file_path.h"
#include "base/memory/weak_ptr.h"

class PrefService;

namespace tor {

class TorService;

// Manages persistent and ephemeral Tor hidden services.
//
// Ephemeral services (via ADD_ONION) exist only while Tor is running.
// Persistent services store their keys on disk and survive restarts.
//
// Usage:
//   auto* mgr = tor_service->hidden_service_manager();
//   mgr->CreateEphemeral(8080, 80, callback);  // local:8080 -> .onion:80
//   mgr->CreatePersistent("my_site", 8080, 80, callback);
class HiddenServiceManager {
 public:
  struct ServiceInfo {
    std::string onion_hostname;  // e.g. "abc123...xyz.onion"
    uint16_t virtual_port;       // Port visible on the .onion address
    uint16_t local_port;         // Local port being forwarded
    bool persistent;             // Whether keys are stored on disk
    std::string name;            // User-friendly name (persistent only)
  };

  using CreateCallback = std::function<void(bool success,
                                            const std::string& onion_hostname)>;

  HiddenServiceManager(TorService* tor_service,
                        const base::FilePath& profile_path,
                        PrefService* prefs);
  ~HiddenServiceManager();

  HiddenServiceManager(const HiddenServiceManager&) = delete;
  HiddenServiceManager& operator=(const HiddenServiceManager&) = delete;

  // Create an ephemeral hidden service (lost on Tor restart).
  void CreateEphemeral(uint16_t local_port,
                       uint16_t virtual_port,
                       CreateCallback callback);

  // Create a persistent hidden service (keys saved to disk).
  void CreatePersistent(const std::string& name,
                        uint16_t local_port,
                        uint16_t virtual_port,
                        CreateCallback callback);

  // Destroy a hidden service by .onion hostname.
  void Destroy(const std::string& onion_hostname);

  // List all active hidden services.
  std::vector<ServiceInfo> GetServices() const;

  // Restore persistent services after Tor restart.
  void RestorePersistentServices();

 private:
  void SaveServiceKeys(const std::string& name,
                       const std::string& onion_hostname,
                       const std::string& private_key);
  std::string LoadServiceKey(const std::string& name);

  raw_ptr<TorService> tor_service_;
  base::FilePath profile_path_;
  raw_ptr<PrefService> prefs_;
  std::map<std::string, ServiceInfo> active_services_;

  base::WeakPtrFactory<HiddenServiceManager> weak_factory_{this};
};

}  // namespace tor

#endif  // TOR_HIDDEN_SERVICE_MANAGER_H_
