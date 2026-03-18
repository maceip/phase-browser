#ifndef TOR_ONION_URL_LOADER_H_
#define TOR_ONION_URL_LOADER_H_

#include "base/component_export.h"
#include "base/memory/raw_ptr.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "mojo/public/cpp/base/big_buffer.h"
#include "net/url_request/redirect_info.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/mojom/url_loader.mojom.h"
#include "services/network/public/mojom/url_loader_factory.mojom.h"

#include <memory>
#include <string>

namespace tor {

// Forwards a single request through the Tor-proxied NetworkContext.
// No interstitial, no loading page — just a transparent proxy layer.
class COMPONENT_EXPORT(TOR) OnionUrlLoader final
    : public network::mojom::URLLoader,
      public network::mojom::URLLoaderClient {
 public:
  using ptr = std::shared_ptr<OnionUrlLoader>;

  explicit OnionUrlLoader(network::mojom::URLLoaderFactory* proxied_factory);
  ~OnionUrlLoader() noexcept override;

  static void StartRequest(
      ptr self,
      const network::ResourceRequest& resource_request,
      mojo::PendingReceiver<network::mojom::URLLoader> receiver,
      mojo::PendingRemote<network::mojom::URLLoaderClient> client);

  // network::mojom::URLLoader:
  void FollowRedirect(
      const std::vector<std::string>& removed_headers,
      const net::HttpRequestHeaders& modified_headers,
      const net::HttpRequestHeaders& modified_cors_exempt_headers,
      const std::optional<::GURL>& new_url) override;
  void SetPriority(net::RequestPriority priority,
                   int32_t intra_priority_value) override;

  // network::mojom::URLLoaderClient:
  void OnReceiveEarlyHints(
      network::mojom::EarlyHintsPtr early_hints) override;
  void OnReceiveResponse(
      network::mojom::URLResponseHeadPtr head,
      mojo::ScopedDataPipeConsumerHandle body,
      std::optional<mojo_base::BigBuffer> cached_metadata) override;
  void OnReceiveRedirect(
      const ::net::RedirectInfo& redirect_info,
      network::mojom::URLResponseHeadPtr head) override;
  void OnUploadProgress(int64_t current_position,
                        int64_t total_size,
                        OnUploadProgressCallback ack_callback) override;
  void OnTransferSizeUpdated(int32_t transfer_size_diff) override;
  void OnComplete(
      const network::URLLoaderCompletionStatus& status) override;

 private:
  raw_ptr<network::mojom::URLLoaderFactory> proxied_factory_;
  mojo::Receiver<network::mojom::URLLoader> receiver_{this};
  mojo::Receiver<network::mojom::URLLoaderClient>
      upstream_client_receiver_{this};
  mojo::Remote<network::mojom::URLLoaderClient> client_;
  mojo::Remote<network::mojom::URLLoader> upstream_loader_;
  std::string original_url_;
};

}  // namespace tor

#endif  // TOR_ONION_URL_LOADER_H_
