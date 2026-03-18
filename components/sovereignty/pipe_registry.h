#ifndef COMPONENTS_SOVEREIGNTY_PIPE_REGISTRY_H_
#define COMPONENTS_SOVEREIGNTY_PIPE_REGISTRY_H_

#include <memory>
#include <string>
#include <vector>

#include "base/component_export.h"
#include "base/supports_user_data.h"
#include "sovereign_pipe.h"

namespace content {
class BrowserContext;
}

namespace sovereignty {

// Central registry of all sovereign pipes for a BrowserContext.
// Owns nothing — pipes register themselves. Lifetime tied to profile.
class COMPONENT_EXPORT(SOVEREIGNTY) PipeRegistry
    : public base::SupportsUserData::Data {
 public:
  PipeRegistry();
  ~PipeRegistry() override;

  // Per-profile factory.
  static PipeRegistry* GetForBrowserContext(
      content::BrowserContext* context);
  static void CreateForBrowserContext(
      content::BrowserContext* context);

  // Registration — pipes call this on creation.
  void RegisterPipe(SovereignPipe* pipe);
  void UnregisterPipe(SovereignPipe* pipe);

  // Lookup.
  SovereignPipe* FindPipeForURL(const GURL& url) const;
  SovereignPipe* FindPipeByName(const std::string& name) const;
  const std::vector<SovereignPipe*>& pipes() const { return pipes_; }

 private:
  std::vector<SovereignPipe*> pipes_;
};

}  // namespace sovereignty

#endif  // COMPONENTS_SOVEREIGNTY_PIPE_REGISTRY_H_
