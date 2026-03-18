#include "onion_url_loader.h"

#include "base/logging.h"
#include "base/containers/span.h"
#include "net/base/net_errors.h"
#include "net/http/http_request_headers.h"
#include "net/http/http_response_headers.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/cpp/url_loader_completion_status.h"
#include "services/network/public/mojom/early_hints.mojom.h"
#include "services/network/public/mojom/url_response_head.mojom.h"
#include "tor_service.h"
#include "url/gurl.h"

namespace tor {

namespace {

constexpr net::NetworkTrafficAnnotationTag kOnionRequestAnnotation =
    net::DefineNetworkTrafficAnnotation("tor_onion_request", R"(
      semantics {
        sender: "Tor Onion Routing"
        description:
          "Fetches a .onion resource through a dedicated Tor SOCKS5 proxy."
        trigger:
          "A user navigates to a .onion hostname while Tor is enabled "
          "and the proxy is ready."
        data:
          "Standard web request metadata and content for the target onion site."
        destination: OTHER
        destination_other: "Tor SOCKS5 proxy running on 127.0.0.1"
      }
      policy {
        cookies_allowed: NO
        setting:
          "This behavior is automatic for .onion traffic when Tor is enabled."
        policy_exception_justification:
          "Not implemented."
      })");

}  // namespace

OnionUrlLoader::OnionUrlLoader(
    network::mojom::URLLoaderFactory* proxied_factory)
    : proxied_factory_(proxied_factory) {}

OnionUrlLoader::~OnionUrlLoader() noexcept = default;

void OnionUrlLoader::StartRequest(
    ptr self,
    const network::ResourceRequest& resource_request,
    mojo::PendingReceiver<network::mojom::URLLoader> receiver,
    mojo::PendingRemote<network::mojom::URLLoaderClient> client) {
  self->receiver_.Bind(std::move(receiver));
  self->client_.Bind(std::move(client));
  self->original_url_ = resource_request.url.spec();

  if (!self->proxied_factory_) {
    network::URLLoaderCompletionStatus status(
        net::ERR_PROXY_CONNECTION_FAILED);
    self->client_->OnComplete(status);
    return;
  }

  self->proxied_factory_->CreateLoaderAndStart(
      self->upstream_loader_.BindNewPipeAndPassReceiver(),
      /*request_id=*/0, /*options=*/0, resource_request,
      self->upstream_client_receiver_.BindNewPipeAndPassRemote(),
      net::MutableNetworkTrafficAnnotationTag(kOnionRequestAnnotation));

  LOG(INFO) << "OnionUrlLoader: forwarding " << resource_request.url
            << " through Tor SOCKS5 proxy";
}

void OnionUrlLoader::FollowRedirect(
    const std::vector<std::string>& removed_headers,
    const net::HttpRequestHeaders& modified_headers,
    const net::HttpRequestHeaders& modified_cors_exempt_headers,
    const std::optional<::GURL>& new_url) {
  if (upstream_loader_) {
    upstream_loader_->FollowRedirect(removed_headers, modified_headers,
                                     modified_cors_exempt_headers, new_url);
  }
}

void OnionUrlLoader::SetPriority(net::RequestPriority priority,
                                 int32_t intra_priority_value) {
  if (upstream_loader_) {
    upstream_loader_->SetPriority(priority, intra_priority_value);
  }
}

void OnionUrlLoader::OnReceiveEarlyHints(
    network::mojom::EarlyHintsPtr early_hints) {
  if (client_) client_->OnReceiveEarlyHints(std::move(early_hints));
}

void OnionUrlLoader::OnReceiveResponse(
    network::mojom::URLResponseHeadPtr head,
    mojo::ScopedDataPipeConsumerHandle body,
    std::optional<mojo_base::BigBuffer> cached_metadata) {
  if (client_) {
    client_->OnReceiveResponse(std::move(head), std::move(body),
                               std::move(cached_metadata));
  }
}

void OnionUrlLoader::OnReceiveRedirect(
    const ::net::RedirectInfo& redirect_info,
    network::mojom::URLResponseHeadPtr head) {
  // SECURITY: Block redirects that leave .onion space.
  //
  // If an onion site redirects to a clearnet URL, two things go wrong:
  //   1. The clearnet request would go through a Tor exit node, leaking to
  //      the exit that the user came from an onion service.
  //   2. The response would be served inside a page context that the browser
  //      considers onion-origin, breaking isolation assumptions.
  //
  // Tor Browser blocks this the same way. The user sees an error and can
  // copy the URL to navigate manually through the clearnet stack.
  if (!TorService::IsOnionHost(redirect_info.new_url.host())) {
    LOG(WARNING) << "OnionUrlLoader: blocked redirect from .onion to "
                 << redirect_info.new_url.scheme() << "://"
                 << redirect_info.new_url.host()
                 << " — cross-boundary redirect not allowed";
    if (client_) {
      network::URLLoaderCompletionStatus status(net::ERR_UNSAFE_REDIRECT);
      client_->OnComplete(status);
    }
    return;
  }

  if (client_) {
    client_->OnReceiveRedirect(redirect_info, std::move(head));
  }
}

void OnionUrlLoader::OnUploadProgress(int64_t current_position,
                                      int64_t total_size,
                                      OnUploadProgressCallback ack_callback) {
  if (client_) {
    client_->OnUploadProgress(current_position, total_size,
                              std::move(ack_callback));
  } else {
    std::move(ack_callback).Run();
  }
}

void OnionUrlLoader::OnTransferSizeUpdated(int32_t transfer_size_diff) {
  if (client_) client_->OnTransferSizeUpdated(transfer_size_diff);
}

void OnionUrlLoader::OnComplete(
    const network::URLLoaderCompletionStatus& status) {
  if (client_) client_->OnComplete(status);
}

}  // namespace tor
