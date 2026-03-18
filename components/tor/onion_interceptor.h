#ifndef TOR_ONION_INTERCEPTOR_H_
#define TOR_ONION_INTERCEPTOR_H_

#include "base/component_export.h"
#include "base/memory/raw_ptr.h"
#include "content/public/browser/url_loader_request_interceptor.h"
#include "services/network/public/cpp/resource_request.h"
#include "tor_service.h"

namespace tor {

// Intercepts .onion URL requests and routes them through the Tor SOCKS5 proxy.
//
// When Tor is ready: forwards requests immediately via OnionUrlLoader.
// When Tor is bootstrapping: holds the request (Chrome shows its normal
// loading spinner) and forwards once OnTorReady fires.
// When Tor is disabled/absent: returns null so Chrome shows ERR_NAME_NOT_RESOLVED.
class COMPONENT_EXPORT(TOR) OnionInterceptor final
    : public content::URLLoaderRequestInterceptor,
      public TorService::Observer {
 public:
  OnionInterceptor();
  ~OnionInterceptor() override;

  void MaybeCreateLoader(
      network::ResourceRequest const& request,
      content::BrowserContext* context,
      LoaderCallback loader_callback) override;

  // TorService::Observer
  void OnTorReady(TorService* service) override;
  void OnTorStopped() override;

 private:
  // Pending request held while waiting for Tor to bootstrap.
  struct PendingRequest {
    PendingRequest();
    ~PendingRequest();
    PendingRequest(PendingRequest&&);
    PendingRequest& operator=(PendingRequest&&);
    network::ResourceRequest request;
    raw_ptr<content::BrowserContext> context;
    LoaderCallback callback;
  };

  std::vector<PendingRequest> pending_requests_;
  raw_ptr<TorService> observed_service_ = nullptr;
};

}  // namespace tor

#endif  // TOR_ONION_INTERCEPTOR_H_
