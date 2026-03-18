#ifndef COMPONENTS_SOVEREIGNTY_SOVEREIGN_PIPE_H_
#define COMPONENTS_SOVEREIGNTY_SOVEREIGN_PIPE_H_

#include <string>

#include "base/component_export.h"
#include "base/observer_list_types.h"
#include "url/gurl.h"

class PrefRegistrySimple;
class PrefService;

namespace network::mojom {
class URLLoaderFactory;
}

namespace content {
class BrowserContext;
}

namespace sovereignty {

// Narrow interface for any network transport pipe (Tor, IPFS, I2P, etc.).
// Each pipe is a component DLL with its own NetworkContext.
class COMPONENT_EXPORT(SOVEREIGNTY) SovereignPipe {
 public:
  virtual ~SovereignPipe() = default;

  // Identity ----------------------------------------------------------
  virtual std::string name() const = 0;          // "tor", "ipfs"
  virtual std::string display_name() const = 0;  // "Tor", "IPFS"

  // Lifecycle ---------------------------------------------------------
  virtual void Start() = 0;
  virtual void Stop() = 0;
  virtual bool is_ready() const = 0;
  virtual bool is_starting() const = 0;

  // URL handling ------------------------------------------------------
  virtual bool CanHandleRequest(const GURL& url) const = 0;
  virtual network::mojom::URLLoaderFactory* GetLoaderFactory(
      const GURL& url) = 0;

  // Prefs -------------------------------------------------------------
  virtual void RegisterPrefs(PrefRegistrySimple* registry) = 0;
  virtual std::string pref_prefix() const = 0;  // "sovereignty.tor"

  // Observer ----------------------------------------------------------
  class COMPONENT_EXPORT(SOVEREIGNTY) Observer
      : public base::CheckedObserver {
   public:
    virtual void OnPipeReady(SovereignPipe* pipe) {}
    virtual void OnPipeStopped(SovereignPipe* pipe) {}
    virtual void OnPipeError(SovereignPipe* pipe,
                             const std::string& error) {}
  };
  virtual void AddObserver(Observer* obs) = 0;
  virtual void RemoveObserver(Observer* obs) = 0;
};

}  // namespace sovereignty

#endif  // COMPONENTS_SOVEREIGNTY_SOVEREIGN_PIPE_H_
