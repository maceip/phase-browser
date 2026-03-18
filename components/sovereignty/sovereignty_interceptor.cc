#include "sovereignty_interceptor.h"

#include "base/logging.h"
#include "base/memory/raw_ptr.h"
#include "services/network/public/cpp/resource_request.h"
#include "content/public/browser/browser_thread.h"
#include "pipe_registry.h"
#include "sovereignty_log.h"

namespace sovereignty {

SovereigntyInterceptor::PendingRequest::PendingRequest() = default;
SovereigntyInterceptor::PendingRequest::~PendingRequest() = default;
SovereigntyInterceptor::PendingRequest::PendingRequest(PendingRequest&&) = default;
SovereigntyInterceptor::PendingRequest&
SovereigntyInterceptor::PendingRequest::operator=(PendingRequest&&) = default;

SovereigntyInterceptor::SovereigntyInterceptor() = default;

SovereigntyInterceptor::~SovereigntyInterceptor() {
  for (auto* pipe : observed_pipes_) {
    pipe->RemoveObserver(this);
  }
}

void SovereigntyInterceptor::MaybeCreateLoader(
    const network::ResourceRequest& request,
    content::BrowserContext* context,
    LoaderCallback callback) {
  auto* registry = PipeRegistry::GetForBrowserContext(context);
  if (!registry) {
    std::move(callback).Run({});
    return;
  }

  auto* pipe = registry->FindPipeForURL(request.url);
  if (!pipe) {
    // No pipe handles this URL — let Chrome handle it normally.
    std::move(callback).Run({});
    return;
  }

  // Pipe is ready — forward immediately.
  if (pipe->is_ready()) {
    auto* factory = pipe->GetLoaderFactory(request.url);
    if (factory) {
      // The pipe-specific interceptor handles the actual forwarding.
      // For now, delegate back to the pipe.
      // TODO: Once pipes expose a CreateLoader method, use it here.
      std::move(callback).Run({});
      return;
    }
  }

  // Pipe is not ready — start it if needed, hold the request.
  if (!pipe->is_starting() && !pipe->is_ready()) {
    pipe->Start();
  }

  if (observed_pipes_.find(pipe) == observed_pipes_.end()) {
    pipe->AddObserver(this);
    observed_pipes_.insert(pipe);
  }

  PendingRequest pending;
  pending.request = request;
  pending.context = context;
  pending.callback = std::move(callback);
  pending.pipe = pipe;
  pending_requests_.push_back(std::move(pending));

  VLOG(1) << "SovereigntyInterceptor: holding request for "
          << request.url.spec() << " (pipe: " << pipe->name()
          << ", " << pending_requests_.size() << " pending)";
}

void SovereigntyInterceptor::OnPipeReady(SovereignPipe* pipe) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);

  std::vector<PendingRequest> remaining;
  for (auto& pending : pending_requests_) {
    if (pending.pipe == pipe) {
      auto* factory = pipe->GetLoaderFactory(pending.request.url);
      if (factory) {
        // Forward through the pipe.
        // TODO: pipe->CreateLoader() once interface is extended.
        std::move(pending.callback).Run({});
      } else {
        std::move(pending.callback).Run({});
      }
    } else {
      remaining.push_back(std::move(pending));
    }
  }
  pending_requests_ = std::move(remaining);

  // Stop observing if no more pending requests for this pipe.
  bool has_pending = false;
  for (const auto& p : pending_requests_) {
    if (p.pipe == pipe) {
      has_pending = true;
      break;
    }
  }
  if (!has_pending) {
    pipe->RemoveObserver(this);
    observed_pipes_.erase(pipe);
  }
}

void SovereigntyInterceptor::OnPipeStopped(SovereignPipe* pipe) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);

  std::vector<PendingRequest> remaining;
  for (auto& pending : pending_requests_) {
    if (pending.pipe == pipe) {
      // Pipe stopped — let Chrome show its error page.
      std::move(pending.callback).Run({});
    } else {
      remaining.push_back(std::move(pending));
    }
  }
  pending_requests_ = std::move(remaining);

  pipe->RemoveObserver(this);
  observed_pipes_.erase(pipe);
}

}  // namespace sovereignty
