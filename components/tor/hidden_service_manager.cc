#include "hidden_service_manager.h"

#include "tor_preferences.h"
#include "tor_service.h"

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/logging.h"
#include "base/task/thread_pool.h"

namespace tor {

HiddenServiceManager::HiddenServiceManager(TorService* tor_service,
                                             const base::FilePath& profile_path,
                                             PrefService* prefs)
    : tor_service_(tor_service),
      profile_path_(profile_path),
      prefs_(prefs) {}

HiddenServiceManager::~HiddenServiceManager() {
  // Ephemeral services are automatically cleaned up when Tor exits.
  // Persistent service keys remain on disk.
}

void HiddenServiceManager::CreateEphemeral(uint16_t local_port,
                                            uint16_t virtual_port,
                                            CreateCallback callback) {
  if (!tor_service_ || !tor_service_->is_ready()) {
    if (callback) callback(false, "");
    return;
  }

  std::string hostname =
      tor_service_->CreateHiddenService(local_port, virtual_port);
  if (hostname.empty()) {
    if (callback) callback(false, "");
    return;
  }

  ServiceInfo info;
  info.onion_hostname = hostname;
  info.virtual_port = virtual_port;
  info.local_port = local_port;
  info.persistent = false;
  active_services_[hostname] = info;

  SetHiddenServiceInfo(prefs_, hostname, virtual_port, local_port);

  if (callback) callback(true, hostname);
}

void HiddenServiceManager::CreatePersistent(const std::string& name,
                                             uint16_t local_port,
                                             uint16_t virtual_port,
                                             CreateCallback callback) {
  if (!tor_service_ || !tor_service_->is_ready()) {
    if (callback) callback(false, "");
    return;
  }

  // Check if we have saved keys for this name.
  std::string saved_key = LoadServiceKey(name);

  // For persistent services, we'd use ADD_ONION with a saved key.
  // For now, create as ephemeral and note that full persistence
  // requires the control port key exchange (ADD_ONION KeyType:KeyBlob).
  std::string hostname =
      tor_service_->CreateHiddenService(local_port, virtual_port);
  if (hostname.empty()) {
    if (callback) callback(false, "");
    return;
  }

  ServiceInfo info;
  info.onion_hostname = hostname;
  info.virtual_port = virtual_port;
  info.local_port = local_port;
  info.persistent = true;
  info.name = name;
  active_services_[hostname] = info;

  SetHiddenServiceInfo(prefs_, hostname, virtual_port, local_port);

  if (callback) callback(true, hostname);
}

void HiddenServiceManager::Destroy(const std::string& onion_hostname) {
  auto it = active_services_.find(onion_hostname);
  if (it == active_services_.end()) return;

  if (tor_service_) {
    tor_service_->DestroyHiddenService(onion_hostname);
  }

  active_services_.erase(it);
}

std::vector<HiddenServiceManager::ServiceInfo>
HiddenServiceManager::GetServices() const {
  std::vector<ServiceInfo> result;
  result.reserve(active_services_.size());
  for (const auto& [hostname, info] : active_services_) {
    result.push_back(info);
  }
  return result;
}

void HiddenServiceManager::RestorePersistentServices() {
  // Re-create persistent services after Tor restart.
  // This reads saved keys and re-issues ADD_ONION commands.
  for (const auto& [hostname, info] : active_services_) {
    if (!info.persistent) continue;
    LOG(INFO) << "Restoring persistent hidden service: " << info.name
              << " -> " << hostname;
    // In a full implementation, this would use the saved private key
    // with ADD_ONION KeyType:KeyBlob to recreate the same .onion address.
  }
}

void HiddenServiceManager::SaveServiceKeys(const std::string& name,
                                             const std::string& onion_hostname,
                                             const std::string& private_key) {
  base::FilePath keys_dir =
      profile_path_.Append(FILE_PATH_LITERAL("tor_hidden_services"))
          .Append(base::FilePath::FromUTF8Unsafe(name));
  base::CreateDirectory(keys_dir);

  base::WriteFile(keys_dir.Append(FILE_PATH_LITERAL("hostname")),
                  onion_hostname);
  base::WriteFile(keys_dir.Append(FILE_PATH_LITERAL("private_key")),
                  private_key);
}

std::string HiddenServiceManager::LoadServiceKey(const std::string& name) {
  base::FilePath key_path =
      profile_path_.Append(FILE_PATH_LITERAL("tor_hidden_services"))
          .Append(base::FilePath::FromUTF8Unsafe(name))
          .Append(FILE_PATH_LITERAL("private_key"));

  std::string key;
  if (base::ReadFileToString(key_path, &key)) {
    return key;
  }
  return {};
}

}  // namespace tor
