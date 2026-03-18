#ifndef COMPONENTS_IPFS_IPFS_PIPE_H_
#define COMPONENTS_IPFS_IPFS_PIPE_H_

#include "components/ipfs/export.h"
#include "components/sovereignty/sovereign_pipe.h"

#include "base/observer_list.h"

namespace network::mojom {
class URLLoaderFactory;
class NetworkContext;
}  // namespace network::mojom

namespace ipfs {

class InterRequestState;

class COMPONENT_EXPORT(IPFS) IpfsPipe final
    : public sovereignty::SovereignPipe {
 public:
  IpfsPipe(InterRequestState* state,
           network::mojom::URLLoaderFactory* loader_factory,
           network::mojom::NetworkContext* network_context);
  ~IpfsPipe() override;

  // sovereignty::SovereignPipe -----------------------------------------
  std::string name() const override;
  std::string display_name() const override;

  void Start() override;
  void Stop() override;
  bool is_ready() const override;
  bool is_starting() const override;

  bool CanHandleRequest(const GURL& url) const override;
  network::mojom::URLLoaderFactory* GetLoaderFactory(const GURL& url) override;

  void RegisterPrefs(PrefRegistrySimple* registry) override;
  std::string pref_prefix() const override;

  void AddObserver(Observer* obs) override;
  void RemoveObserver(Observer* obs) override;

 private:
  raw_ptr<InterRequestState> state_;
  raw_ptr<network::mojom::URLLoaderFactory> loader_factory_;
  raw_ptr<network::mojom::NetworkContext> network_context_;
  base::ObserverList<Observer> observers_;
};

}  // namespace ipfs

#endif  // COMPONENTS_IPFS_IPFS_PIPE_H_
