#include "pipe_registry.h"

#include "base/logging.h"
#include "base/supports_user_data.h"
#include "content/public/browser/browser_context.h"

namespace sovereignty {

namespace {
const char kPipeRegistryKey[] = "sovereignty_pipe_registry";
}

PipeRegistry::PipeRegistry() = default;
PipeRegistry::~PipeRegistry() = default;

// static
void PipeRegistry::CreateForBrowserContext(
    content::BrowserContext* context) {
  if (!context->GetUserData(kPipeRegistryKey)) {
    context->SetUserData(kPipeRegistryKey,
                         std::make_unique<PipeRegistry>());
  }
}

// static
PipeRegistry* PipeRegistry::GetForBrowserContext(
    content::BrowserContext* context) {
  return static_cast<PipeRegistry*>(
      context->GetUserData(kPipeRegistryKey));
}

void PipeRegistry::RegisterPipe(SovereignPipe* pipe) {
  VLOG(1) << "PipeRegistry: registered pipe '" << pipe->name() << "'";
  pipes_.push_back(pipe);
}

void PipeRegistry::UnregisterPipe(SovereignPipe* pipe) {
  auto it = std::find(pipes_.begin(), pipes_.end(), pipe);
  if (it != pipes_.end()) {
    pipes_.erase(it);
    VLOG(1) << "PipeRegistry: unregistered pipe '" << pipe->name() << "'";
  }
}

SovereignPipe* PipeRegistry::FindPipeForURL(const GURL& url) const {
  for (auto* pipe : pipes_) {
    if (pipe->CanHandleRequest(url)) {
      return pipe;
    }
  }
  return nullptr;
}

SovereignPipe* PipeRegistry::FindPipeByName(
    const std::string& name) const {
  for (auto* pipe : pipes_) {
    if (pipe->name() == name) {
      return pipe;
    }
  }
  return nullptr;
}

}  // namespace sovereignty
