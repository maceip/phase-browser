#ifndef TOR_SERVICE_H_
#define TOR_SERVICE_H_

#include <memory>
#include <string>
#include <string_view>

#include "base/component_export.h"
#include "build/build_config.h"
#include "base/memory/weak_ptr.h"
#include "base/observer_list.h"
#include "base/observer_list_types.h"
#include "base/supports_user_data.h"
#include "components/prefs/pref_change_registrar.h"
#include "components/sovereignty/sovereignty_log.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "services/network/public/mojom/network_context.mojom.h"
#include "services/network/public/mojom/url_loader_factory.mojom.h"

class PrefService;
namespace content {
class BrowserContext;
}

#if BUILDFLAG(IS_ANDROID)
namespace tor::android {
class TorInProcess;
}
#endif

namespace tor {

class TorProcessManager;

// Per-BrowserContext service managing the Tor client process and .onion
// network routing.
class COMPONENT_EXPORT(TOR) TorService
    : public base::SupportsUserData::Data {
 public:
  class COMPONENT_EXPORT(TOR) Observer : public base::CheckedObserver {
   public:
    virtual void OnTorReady(TorService* service) = 0;
    virtual void OnTorBootstrapProgress(int percent) {}
    virtual void OnTorStopped() {}
  };

  TorService(const base::FilePath& profile_path, PrefService* prefs);
  ~TorService() noexcept override;

  TorService(const TorService&) = delete;
  TorService& operator=(const TorService&) = delete;

  static void CreateForBrowserContext(content::BrowserContext* context,
                                      PrefService* prefs);
  static TorService* FromBrowserContext(content::BrowserContext* context);

  // Start/stop the Tor process. Start() is async.
  void Start();
  void Stop();

  bool is_ready() const { return is_ready_; }
  bool startup_pending() const { return startup_pending_; }
  uint16_t socks_port() const;
  int bootstrap_progress() const { return bootstrap_progress_; }
  PrefService* prefs() const { return prefs_; }

  network::mojom::URLLoaderFactory* GetOnionLoaderFactory(
      const std::string& onion_host);

  static bool IsOnionHost(std::string_view host);

  void AddObserver(Observer* observer);
  void RemoveObserver(Observer* observer);

  std::string CreateHiddenService(uint16_t local_port,
                                  uint16_t virtual_port = 80);
  void DestroyHiddenService(const std::string& onion_hostname);

  base::WeakPtr<TorService> GetWeakPtr() {
    return weak_factory_.GetWeakPtr();
  }

 private:
  void OnTorStartComplete(bool success);
  void OnBootstrapProgress(int percent);
  void EnsureOnionNetworkContext(const std::string& onion_host);
  void LogProcessEvent(sovereignty::LogLevel level,
                       const std::string& message,
                       bool include_stack);

  // Called when the user flips the tor enabled pref.
  void OnTorEnabledPrefChanged();

#if BUILDFLAG(IS_ANDROID)
  // Polls the in-process Tor instance for readiness.
  void PollTorInProcess();
  std::unique_ptr<android::TorInProcess> tor_in_process_;
#endif

  base::FilePath profile_path_;
  raw_ptr<PrefService> prefs_;
  bool is_ready_ = false;
  bool startup_pending_ = false;
  int bootstrap_progress_ = 0;
  int last_logged_bootstrap_progress_ = -10;

  std::shared_ptr<TorProcessManager> process_manager_;
  base::ObserverList<Observer> observers_;

  // Watches the sovereignty.tor.enabled pref for runtime toggling.
  PrefChangeRegistrar pref_registrar_;

  struct OnionContext {
    OnionContext();
    ~OnionContext();
    OnionContext(OnionContext&&);
    OnionContext& operator=(OnionContext&&);
    mojo::Remote<network::mojom::NetworkContext> network_context;
    mojo::Remote<network::mojom::URLLoaderFactory> loader_factory;
  };
  std::map<std::string, OnionContext> onion_contexts_;

  base::WeakPtrFactory<TorService> weak_factory_{this};
};

}  // namespace tor

#endif  // TOR_SERVICE_H_
