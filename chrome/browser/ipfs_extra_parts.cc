#include "ipfs_extra_parts.h"

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/supports_user_data.h"
#include "profiles/profile.h"

#include <components/ipfs/inter_request_state.h>
#include <components/prefs/pref_service.h>
#include <components/prefs/pref_change_registrar.h>
#include <components/sovereignty/context_prefs.h>
#include <components/sovereignty/sovereignty_log.h>
#include <components/tor/tor_features.h>
#include <components/tor/tor_preferences.h>
#include <components/tor/tor_service.h>

#include <string>

namespace {

constexpr char kIpfsSettingsLoggerKey[] = "ipfs_settings_logger_userdata";
constexpr char kDnslinkFallbackPref[] =
    "sovereignty.ipfs.dnslink.fallback_to_gateway";
constexpr char kDiscoveryHttpPref[] = "sovereignty.ipfs.discovery.http";

class IpfsSettingsLogger : public base::SupportsUserData::Data {
 public:
  explicit IpfsSettingsLogger(PrefService* prefs) : prefs_(prefs) {
    if (!prefs_) {
      return;
    }

    registrar_.Init(prefs_);
    registrar_.Add(
        kDnslinkFallbackPref,
        base::BindRepeating(&IpfsSettingsLogger::OnDnslinkFallbackChanged,
                            base::Unretained(this)));
    registrar_.Add(
        kDiscoveryHttpPref,
        base::BindRepeating(&IpfsSettingsLogger::OnDiscoveryHttpChanged,
                            base::Unretained(this)));
  }

 private:
  void OnDnslinkFallbackChanged() {
    sovereignty::SovLogInfo(
        prefs_, "ipfs",
        std::string("DNSLink fallback to gateway ") +
            (prefs_->GetBoolean(kDnslinkFallbackPref) ? "enabled by user"
                                                      : "disabled by user"));
  }

  void OnDiscoveryHttpChanged() {
    sovereignty::SovLogInfo(
        prefs_, "ipfs",
        std::string("HTTP gateway discovery ") +
            (prefs_->GetBoolean(kDiscoveryHttpPref) ? "enabled by user"
                                                    : "disabled by user"));
  }

  raw_ptr<PrefService> prefs_ = nullptr;
  PrefChangeRegistrar registrar_;
};

}  // namespace

void IpfsExtraParts::PostProfileInit(Profile* profile, bool /* is_initial_profile */ ) {
  DCHECK(profile);
  sovereignty::AttachPrefsToBrowserContext(profile, profile->GetPrefs());
  ipfs::InterRequestState::CreateForBrowserContext(profile, profile->GetPrefs());
  profile->SetUserData(
      kIpfsSettingsLoggerKey,
      std::make_unique<IpfsSettingsLogger>(profile->GetPrefs()));

  // Create the Tor service (registers pref observer for runtime toggling).
  if (base::FeatureList::IsEnabled(tor::kEnableTor)) {
    tor::TorService::CreateForBrowserContext(profile, profile->GetPrefs());
    auto* tor_service = tor::TorService::FromBrowserContext(profile);
    if (tor_service) {
      // If the user previously enabled Tor, start it now.
      PrefService* prefs = profile->GetPrefs();
      if (prefs && prefs->GetBoolean(tor::GetTorEnabledPrefName())) {
        tor_service->Start();
      }
    }
  }
}
