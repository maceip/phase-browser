#include "onion_interceptor.h"

#include "onion_url_loader.h"
#include "tor_service.h"

#include "base/logging.h"
#include "components/sovereignty/context_prefs.h"
#include "components/sovereignty/sovereignty_log.h"
#include "content/public/browser/browser_thread.h"
#include "services/network/public/cpp/resource_request.h"

namespace tor {

OnionInterceptor::PendingRequest::PendingRequest() = default;
OnionInterceptor::PendingRequest::~PendingRequest() = default;
OnionInterceptor::PendingRequest::PendingRequest(PendingRequest&&) = default;
OnionInterceptor::PendingRequest& OnionInterceptor::PendingRequest::operator=(PendingRequest&&) = default;

OnionInterceptor::OnionInterceptor() = default;

OnionInterceptor::~OnionInterceptor() {
  if (observed_service_) {
    observed_service_->RemoveObserver(this);
  }
}

void OnionInterceptor::MaybeCreateLoader(
    network::ResourceRequest const& request,
    content::BrowserContext* context,
    LoaderCallback loader_callback) {
  if (!TorService::IsOnionHost(request.url.host())) {
    std::move(loader_callback).Run({});
    return;
  }

  TorService* tor_service = TorService::FromBrowserContext(context);
  if (!tor_service) {
    // No Tor component — let Chrome handle it (ERR_NAME_NOT_RESOLVED).
    const std::string message =
        "Onion request received but TorService is not available for " +
        request.url.spec();
    LOG(ERROR) << "OnionInterceptor: " << message;
    sovereignty::SovLogError(
        sovereignty::GetPrefsFromBrowserContext(context), "tor", message);
    std::move(loader_callback).Run({});
    return;
  }

  LOG(INFO) << "OnionInterceptor: .onion request: " << request.url.spec();
  sovereignty::SovLogInfo(
      tor_service->prefs(), "tor", "Intercepted onion request " + request.url.spec());

  // Tor is ready — forward immediately through the SOCKS5 proxy.
  if (tor_service->is_ready()) {
    const std::string onion_host(request.url.host());
    auto* factory = tor_service->GetOnionLoaderFactory(onion_host);
    if (factory) {
      auto loader = std::make_shared<OnionUrlLoader>(factory);
      sovereignty::SovLogInfo(
          tor_service->prefs(), "tor",
          "Forwarding onion request immediately through Tor for " +
              request.url.spec());
      std::move(loader_callback)
          .Run(base::BindOnce(&OnionUrlLoader::StartRequest, loader));
      return;
    }
    // Factory creation failed — fall through to pending queue so it
    // retries once the network context is established.
  }

  // Tor is not ready. Kick off startup if needed.
  if (!tor_service->startup_pending() && !tor_service->is_ready()) {
    sovereignty::SovLogInfo(
        tor_service->prefs(), "tor",
        "Tor not ready for onion request; starting service for " +
            request.url.spec());
    tor_service->Start();
  }

  // Hold the request. Chrome shows its normal loading spinner.
  // We'll fire the callback when OnTorReady() is called.
  if (!observed_service_) {
    observed_service_ = tor_service;
    tor_service->AddObserver(this);
  }

  PendingRequest pending;
  pending.request = request;
  pending.context = context;
  pending.callback = std::move(loader_callback);
  pending_requests_.push_back(std::move(pending));

  LOG(INFO) << "OnionInterceptor: holding request, waiting for Tor bootstrap ("
            << pending_requests_.size() << " pending)";
  sovereignty::SovLogWarn(
      tor_service->prefs(), "tor",
      "Holding onion request until Tor is ready: " + request.url.spec());
}

void OnionInterceptor::OnTorReady(TorService* service) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  LOG(INFO) << "OnionInterceptor: Tor ready, forwarding "
            << pending_requests_.size() << " pending requests";
  sovereignty::SovLogInfo(
      service->prefs(), "tor",
      "Tor ready; forwarding " + base::NumberToString(pending_requests_.size()) +
          " pending onion request(s)");

  // Forward all held requests through the now-ready SOCKS5 proxy.
  for (auto& pending : pending_requests_) {
    const std::string onion_host(pending.request.url.host());
    auto* factory = service->GetOnionLoaderFactory(onion_host);
    if (factory) {
      auto loader = std::make_shared<OnionUrlLoader>(factory);
      std::move(pending.callback)
          .Run(base::BindOnce(&OnionUrlLoader::StartRequest, loader));
    } else {
      LOG(ERROR) << "OnionInterceptor: no loader factory for " << onion_host;
      sovereignty::SovLogErrorWithStack(
          service->prefs(), "tor",
          "No loader factory available for onion host " + onion_host);
      std::move(pending.callback).Run({});
    }
  }
  pending_requests_.clear();

  // Stop observing — we only need the notification once.
  if (observed_service_) {
    observed_service_->RemoveObserver(this);
    observed_service_ = nullptr;
  }
}

void OnionInterceptor::OnTorStopped() {
  // Tor was stopped while we had pending requests — fail them so Chrome
  // shows its standard error page.
  LOG(WARNING) << "OnionInterceptor: Tor stopped with "
               << pending_requests_.size() << " pending requests";
  if (observed_service_) {
    sovereignty::SovLogWarn(
        observed_service_->prefs(), "tor",
        "Tor stopped with " + base::NumberToString(pending_requests_.size()) +
            " pending onion request(s)");
  }

  for (auto& pending : pending_requests_) {
    std::move(pending.callback).Run({});
  }
  pending_requests_.clear();

  if (observed_service_) {
    observed_service_->RemoveObserver(this);
    observed_service_ = nullptr;
  }
}

}  // namespace tor
