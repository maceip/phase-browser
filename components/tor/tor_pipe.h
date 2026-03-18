#ifndef COMPONENTS_TOR_TOR_PIPE_H_
#define COMPONENTS_TOR_TOR_PIPE_H_

#include <string>

#include "base/component_export.h"
#include "base/observer_list.h"
#include "base/memory/raw_ptr.h"
#include "components/sovereignty/sovereign_pipe.h"
#include "components/tor/tor_service.h"

namespace tor {

// Adapter that wraps TorService to implement the SovereignPipe interface,
// allowing the sovereignty framework to manage Tor as a generic pipe.
class COMPONENT_EXPORT(TOR) TorPipe : public sovereignty::SovereignPipe,
                                      public TorService::Observer {
 public:
  // |service| must outlive this object. Not owned.
  explicit TorPipe(TorService* service);
  ~TorPipe() override;

  TorPipe(const TorPipe&) = delete;
  TorPipe& operator=(const TorPipe&) = delete;

  // sovereignty::SovereignPipe:
  std::string name() const override;
  std::string display_name() const override;
  void Start() override;
  void Stop() override;
  bool is_ready() const override;
  bool is_starting() const override;
  bool CanHandleRequest(const GURL& url) const override;
  network::mojom::URLLoaderFactory* GetLoaderFactory(
      const GURL& url) override;
  void RegisterPrefs(PrefRegistrySimple* registry) override;
  std::string pref_prefix() const override;
  void AddObserver(sovereignty::SovereignPipe::Observer* obs) override;
  void RemoveObserver(sovereignty::SovereignPipe::Observer* obs) override;

  // TorService::Observer:
  void OnTorReady(TorService* service) override;
  void OnTorStopped() override;

 private:
  raw_ptr<TorService> service_;
  base::ObserverList<sovereignty::SovereignPipe::Observer> observers_;
};

}  // namespace tor

#endif  // COMPONENTS_TOR_TOR_PIPE_H_
