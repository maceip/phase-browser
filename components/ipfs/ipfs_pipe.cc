#include "components/ipfs/ipfs_pipe.h"

#include "components/ipfs/inter_request_state.h"
#include "components/ipfs/preferences.h"

#include "base/logging.h"
#include "base/strings/string_util.h"
#include "url/gurl.h"

namespace ipfs {

IpfsPipe::IpfsPipe(InterRequestState* state,
                   network::mojom::URLLoaderFactory* loader_factory,
                   network::mojom::NetworkContext* network_context)
    : state_(state),
      loader_factory_(loader_factory),
      network_context_(network_context) {}

IpfsPipe::~IpfsPipe() = default;

std::string IpfsPipe::name() const {
  return "ipfs";
}

std::string IpfsPipe::display_name() const {
  return "IPFS";
}

void IpfsPipe::Start() {
  // IPFS is always ready once InterRequestState exists; nothing to do.
}

void IpfsPipe::Stop() {
  // No-op: IPFS has no bootstrap phase to tear down.
}

bool IpfsPipe::is_ready() const {
  return true;
}

bool IpfsPipe::is_starting() const {
  return false;
}

bool IpfsPipe::CanHandleRequest(const GURL& url) const {
  // Native IPFS / IPNS schemes.
  if (url.SchemeIs("ipfs") || url.SchemeIs("ipns")) {
    return true;
  }

  // Gateway-style path prefixes: /ipfs/... or /ipns/...
  const std::string path(url.path());
  if (base::StartsWith(path, "/ipfs/", base::CompareCase::SENSITIVE) ||
      base::StartsWith(path, "/ipns/", base::CompareCase::SENSITIVE)) {
    return true;
  }

  // ENS / Unstoppable Domains TLDs.
  const std::string host(url.host());
  if (base::EndsWith(host, ".eth", base::CompareCase::INSENSITIVE_ASCII) ||
      base::EndsWith(host, ".crypto", base::CompareCase::INSENSITIVE_ASCII)) {
    return true;
  }

  return false;
}

network::mojom::URLLoaderFactory* IpfsPipe::GetLoaderFactory(
    const GURL& url) {
  return loader_factory_;
}

void IpfsPipe::RegisterPrefs(PrefRegistrySimple* registry) {
  ipfs::RegisterPreferences(registry);
}

std::string IpfsPipe::pref_prefix() const {
  return "sovereignty.ipfs";
}

void IpfsPipe::AddObserver(Observer* obs) {
  observers_.AddObserver(obs);
  // IPFS is always ready, so fire immediately.
  obs->OnPipeReady(this);
}

void IpfsPipe::RemoveObserver(Observer* obs) {
  observers_.RemoveObserver(obs);
}

}  // namespace ipfs
