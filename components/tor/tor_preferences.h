#ifndef TOR_PREFERENCES_H_
#define TOR_PREFERENCES_H_

#include <string>

#include "base/component_export.h"

class PrefRegistrySimple;
class PrefService;

namespace tor {

// Returns the pref name for the Tor enabled toggle.
COMPONENT_EXPORT(TOR) const char* GetTorEnabledPrefName();

// Register Tor-specific preferences.
COMPONENT_EXPORT(TOR) void RegisterTorPreferences(PrefRegistrySimple* registry);

// Status management for preferences UI.
COMPONENT_EXPORT(TOR) void SetTorServiceStatus(PrefService* prefs, const std::string& status);
COMPONENT_EXPORT(TOR) void SetTorServiceInfo(PrefService* prefs,
                       uint16_t socks_port,
                       uint16_t control_port,
                       const std::string& data_dir);
COMPONENT_EXPORT(TOR) void LogTorError(PrefService* prefs, const std::string& error);

// Hidden service status.
COMPONENT_EXPORT(TOR) void SetHiddenServiceInfo(PrefService* prefs,
                          const std::string& onion_hostname,
                          uint16_t virtual_port,
                          uint16_t local_port);

}  // namespace tor

#endif  // TOR_PREFERENCES_H_
