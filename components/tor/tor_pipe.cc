#include "components/tor/tor_pipe.h"

#include "components/tor/tor_preferences.h"
#include "url/gurl.h"

namespace tor {

TorPipe::TorPipe(TorService* service) : service_(service) {
  service_->AddObserver(this);
}

TorPipe::~TorPipe() {
  service_->RemoveObserver(this);
}

std::string TorPipe::name() const {
  return "tor";
}

std::string TorPipe::display_name() const {
  return "Tor";
}

void TorPipe::Start() {
  service_->Start();
}

void TorPipe::Stop() {
  service_->Stop();
}

bool TorPipe::is_ready() const {
  return service_->is_ready();
}

bool TorPipe::is_starting() const {
  return service_->startup_pending();
}

bool TorPipe::CanHandleRequest(const GURL& url) const {
  return TorService::IsOnionHost(url.host());
}

network::mojom::URLLoaderFactory* TorPipe::GetLoaderFactory(
    const GURL& url) {
  return service_->GetOnionLoaderFactory(std::string(url.host()));
}

void TorPipe::RegisterPrefs(PrefRegistrySimple* registry) {
  tor::RegisterTorPreferences(registry);
}

std::string TorPipe::pref_prefix() const {
  return "sovereignty.tor";
}

void TorPipe::AddObserver(sovereignty::SovereignPipe::Observer* obs) {
  observers_.AddObserver(obs);
}

void TorPipe::RemoveObserver(sovereignty::SovereignPipe::Observer* obs) {
  observers_.RemoveObserver(obs);
}

void TorPipe::OnTorReady(TorService* service) {
  for (auto& obs : observers_) {
    obs.OnPipeReady(this);
  }
}

void TorPipe::OnTorStopped() {
  for (auto& obs : observers_) {
    obs.OnPipeStopped(this);
  }
}

}  // namespace tor
