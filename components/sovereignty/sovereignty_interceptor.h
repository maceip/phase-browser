#ifndef COMPONENTS_SOVEREIGNTY_SOVEREIGNTY_INTERCEPTOR_H_
#define COMPONENTS_SOVEREIGNTY_SOVEREIGNTY_INTERCEPTOR_H_

#include "base/component_export.h"
#include "content/public/browser/url_loader_request_interceptor.h"
#include "services/network/public/cpp/resource_request.h"
#include "base/memory/raw_ptr.h"
#include <set>
#include "sovereign_pipe.h"

namespace sovereignty {

class PipeRegistry;

// Single interceptor that queries PipeRegistry for all sovereign pipes.
// Replaces individual Tor/IPFS interceptors with one entry point.
class COMPONENT_EXPORT(SOVEREIGNTY) SovereigntyInterceptor final
    : public content::URLLoaderRequestInterceptor,
      public SovereignPipe::Observer {
 public:
  SovereigntyInterceptor();
  ~SovereigntyInterceptor() override;

  // content::URLLoaderRequestInterceptor:
  void MaybeCreateLoader(
      const network::ResourceRequest& request,
      content::BrowserContext* context,
      content::URLLoaderRequestInterceptor::LoaderCallback callback) override;

  // SovereignPipe::Observer:
  void OnPipeReady(SovereignPipe* pipe) override;
  void OnPipeStopped(SovereignPipe* pipe) override;

 private:
  struct PendingRequest {
    PendingRequest();
    ~PendingRequest();
    PendingRequest(PendingRequest&&);
    PendingRequest& operator=(PendingRequest&&);

    network::ResourceRequest request;
    raw_ptr<content::BrowserContext> context;
    LoaderCallback callback;
    raw_ptr<SovereignPipe> pipe;
  };

  std::vector<PendingRequest> pending_requests_;
  std::set<SovereignPipe*> observed_pipes_;
};

}  // namespace sovereignty

#endif  // COMPONENTS_SOVEREIGNTY_SOVEREIGNTY_INTERCEPTOR_H_
