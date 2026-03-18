#include "tor_preferences.h"

#include "base/logging.h"
#include "base/strings/string_number_conversions.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"

namespace tor {

// Pref paths — must match the settings UI bindings in
// sovereignty_tor_subpage.html (prefs.sovereignty.tor.*).
constexpr char kTorEnabled[] = "sovereignty.tor.enabled";
constexpr char kTorServiceStatus[] = "sovereignty.tor.status";
constexpr char kTorSocksPort[] = "sovereignty.tor.socks_port";
constexpr char kTorControlPort[] = "sovereignty.tor.control_port";
constexpr char kTorDataDir[] = "sovereignty.tor.data_dir";
constexpr char kTorErrors[] = "sovereignty.tor.errors";
constexpr char kTorHiddenServices[] = "sovereignty.tor.hidden_services";

const char* GetTorEnabledPrefName() {
  return kTorEnabled;
}

void RegisterTorPreferences(PrefRegistrySimple* registry) {
  registry->RegisterBooleanPref(kTorEnabled, false);
  registry->RegisterStringPref(kTorServiceStatus, "not_started");
  registry->RegisterIntegerPref(kTorSocksPort, 0);
  registry->RegisterIntegerPref(kTorControlPort, 0);
  registry->RegisterStringPref(kTorDataDir, "");
  registry->RegisterListPref(kTorErrors);
  registry->RegisterDictionaryPref(kTorHiddenServices);
}

void SetTorServiceStatus(PrefService* prefs, const std::string& status) {
  if (!prefs) return;
  prefs->SetString(kTorServiceStatus, status);
}

void SetTorServiceInfo(PrefService* prefs,
                       uint16_t socks_port,
                       uint16_t control_port,
                       const std::string& data_dir) {
  if (!prefs) return;
  prefs->SetInteger(kTorSocksPort, socks_port);
  prefs->SetInteger(kTorControlPort, control_port);
  prefs->SetString(kTorDataDir, data_dir);
}

void LogTorError(PrefService* prefs, const std::string& error) {
  if (!prefs) return;
  base::Value::List errors = prefs->GetList(kTorErrors).Clone();
  // Keep only last 50 errors.
  while (errors.size() >= 50) {
    errors.erase(errors.begin());
  }
  errors.Append(error);
  prefs->SetList(kTorErrors, std::move(errors));
  LOG(ERROR) << "Tor error logged: " << error;
}

void SetHiddenServiceInfo(PrefService* prefs,
                          const std::string& onion_hostname,
                          uint16_t virtual_port,
                          uint16_t local_port) {
  if (!prefs) return;
  base::Value::Dict services = prefs->GetDict(kTorHiddenServices).Clone();
  base::Value::Dict info;
  info.Set("virtual_port", static_cast<int>(virtual_port));
  info.Set("local_port", static_cast<int>(local_port));
  services.Set(onion_hostname, std::move(info));
  prefs->SetDict(kTorHiddenServices, std::move(services));
}

}  // namespace tor
