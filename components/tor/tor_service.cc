#include "tor_service.h"

#include "tor_process_manager.h"
#include "tor_preferences.h"
#include "tor_control_util.h"
#include "components/prefs/pref_service.h"
#include "components/sovereignty/sovereignty_log.h"

#include "base/files/file_path.h"
#include "base/logging.h"
#include "base/path_service.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/thread_pool.h"
#include "build/build_config.h"

#if BUILDFLAG(IS_ANDROID)
#include "components/tor/android/tor_jni_bridge.h"
#endif
#include "content/public/browser/browser_context.h"
#include "content/public/browser/browser_thread.h"
#include "content/public/browser/network_service_instance.h"
#include "net/proxy_resolution/proxy_config.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "url/gurl.h"
#include "url/origin.h"

namespace tor {

TorService::OnionContext::OnionContext() = default;
TorService::OnionContext::~OnionContext() = default;
TorService::OnionContext::OnionContext(OnionContext&&) = default;
TorService::OnionContext& TorService::OnionContext::operator=(OnionContext&&) = default;

namespace {

constexpr char kUserDataKey[] = "tor_service_userdata";

constexpr net::NetworkTrafficAnnotationTag kTorOnionProxyAnnotation =
    net::DefineNetworkTrafficAnnotation("tor_onion_proxy", R"(
      semantics {
        sender: "Tor Onion Routing"
        description:
          "Routes .onion navigations through a local Tor-managed SOCKS5 proxy "
          "using a dedicated Chromium network context."
        trigger:
          "A user navigates to a .onion hostname while Tor is enabled."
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

TorService::TorService(const base::FilePath& profile_path, PrefService* prefs)
    : profile_path_(profile_path), prefs_(prefs) {
  // Watch the enabled pref so we can start/stop at runtime when the user
  // flips the toggle in chrome://settings/sovereignty/tor.
  if (prefs_) {
    pref_registrar_.Init(prefs_);
    pref_registrar_.Add(
        GetTorEnabledPrefName(),
        base::BindRepeating(&TorService::OnTorEnabledPrefChanged,
                            base::Unretained(this)));
  }
}

TorService::~TorService() noexcept {
  onion_contexts_.clear();
  if (process_manager_) {
    process_manager_->Stop();
  }
}

// static
void TorService::CreateForBrowserContext(content::BrowserContext* context,
                                         PrefService* prefs) {
  DCHECK(context);
  DCHECK(prefs);
  auto service = std::make_unique<TorService>(context->GetPath(), prefs);
  context->SetUserData(kUserDataKey, std::move(service));
}

// static
TorService* TorService::FromBrowserContext(content::BrowserContext* context) {
  if (!context) return nullptr;
  return static_cast<TorService*>(context->GetUserData(kUserDataKey));
}

// static
bool TorService::IsOnionHost(std::string_view host) {
  constexpr std::string_view kSuffix = ".onion";
  if (host.size() < kSuffix.size()) return false;
  return host.substr(host.size() - kSuffix.size()) == kSuffix;
}

void TorService::OnTorEnabledPrefChanged() {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  if (!prefs_) return;

  bool enabled = prefs_->GetBoolean(GetTorEnabledPrefName());
  if (enabled) {
    sovereignty::SovLogInfo(prefs_, "tor", "Tor enabled by user");
    Start();
  } else {
    sovereignty::SovLogInfo(prefs_, "tor", "Tor disabled by user");
    Stop();
  }
}

void TorService::Start() {
  if (is_ready_ || startup_pending_) return;

  if (prefs_ && !prefs_->GetBoolean(GetTorEnabledPrefName())) {
    sovereignty::SovLogInfo(prefs_, "tor", "Tor disabled by user preference");
    SetTorServiceStatus(prefs_, "disabled");
    return;
  }

  startup_pending_ = true;
  last_logged_bootstrap_progress_ = -10;
  SetTorServiceStatus(prefs_, "starting");
  sovereignty::SovLogInfo(prefs_, "tor", "Starting Tor client...");

#if BUILDFLAG(IS_ANDROID)
  // Android: run Tor in-process via JNI bridge.
  std::string data_dir = profile_path_.Append(FILE_PATH_LITERAL("tor_data"))
                             .AsUTF8Unsafe();

  if (!tor_in_process_) {
    tor_in_process_ = std::make_unique<android::TorInProcess>();
  }
  tor_in_process_->Start(data_dir);

  // The JNI bridge fires callbacks to Java which we don't use directly here.
  // Instead, poll for readiness from a timer.
  base::WeakPtr<TorService> weak_this = weak_factory_.GetWeakPtr();
  base::ThreadPool::PostDelayedTask(
      FROM_HERE, {base::TaskPriority::USER_VISIBLE},
      base::BindOnce(&TorService::PollTorInProcess, weak_this),
      base::Seconds(1));
#else
  // Desktop: run Tor as a child process.
  TorProcessManager::Config cfg;
  cfg.data_dir = profile_path_.Append(FILE_PATH_LITERAL("tor_data"));

  base::FilePath exe_dir;
  if (base::PathService::Get(base::DIR_EXE, &exe_dir)) {
#if BUILDFLAG(IS_WIN)
    cfg.tor_binary_path = exe_dir.Append(FILE_PATH_LITERAL("tor.exe"));
#else
    cfg.tor_binary_path = exe_dir.Append(FILE_PATH_LITERAL("tor"));
#endif
  }

  base::WeakPtr<TorService> weak_this = weak_factory_.GetWeakPtr();
  process_manager_ = std::make_shared<TorProcessManager>(std::move(cfg));
  process_manager_->set_diagnostic_callback(
      [weak_this](sovereignty::LogLevel level,
                  const std::string& message,
                  bool include_stack) {
        content::GetUIThreadTaskRunner({})->PostTask(
            FROM_HERE,
            base::BindOnce(
                [](base::WeakPtr<TorService> weak_service,
                   sovereignty::LogLevel log_level,
                   std::string log_message,
                   bool with_stack) {
                  if (!weak_service) {
                    return;
                  }
                  weak_service->LogProcessEvent(log_level, log_message,
                                                with_stack);
                },
                weak_this, level, message, include_stack));
      });

  process_manager_->set_bootstrap_callback(
      [weak_this](int percent) {
        content::GetUIThreadTaskRunner({})->PostTask(
            FROM_HERE,
            base::BindOnce(&TorService::OnBootstrapProgress, weak_this,
                           percent));
      });

  auto manager = process_manager_;
  base::ThreadPool::PostTask(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(
          [](std::shared_ptr<TorProcessManager> mgr,
             base::WeakPtr<TorService> weak_svc) {
            mgr->Start([weak_svc](bool success) {
              content::GetUIThreadTaskRunner({})->PostTask(
                  FROM_HERE,
                  base::BindOnce(&TorService::OnTorStartComplete, weak_svc,
                                 success));
            });
          },
          manager, weak_this));
#endif  // BUILDFLAG(IS_ANDROID)
}

void TorService::Stop() {
#if BUILDFLAG(IS_ANDROID)
  if (tor_in_process_) {
    tor_in_process_->Stop();
  }
#else
  if (process_manager_) {
    process_manager_->Stop();
  }
#endif
  is_ready_ = false;
  startup_pending_ = false;
  bootstrap_progress_ = 0;
  last_logged_bootstrap_progress_ = -10;
  onion_contexts_.clear();
  SetTorServiceStatus(prefs_, "stopped");
  SetTorServiceInfo(prefs_, 0, 0, "");

  sovereignty::SovLogInfo(prefs_, "tor", "Tor stopped");

  for (auto& observer : observers_) {
    observer.OnTorStopped();
  }
}

uint16_t TorService::socks_port() const {
#if BUILDFLAG(IS_ANDROID)
  if (tor_in_process_) return tor_in_process_->socks_port();
#else
  if (process_manager_) return process_manager_->socks_port();
#endif
  return 0;
}

void TorService::OnTorStartComplete(bool success) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  startup_pending_ = false;

  if (success) {
    is_ready_ = true;
    uint16_t sp = socks_port();
    uint16_t cp = process_manager_ ? process_manager_->control_port() : 0;

    SetTorServiceStatus(prefs_, "running");
    SetTorServiceInfo(prefs_, sp, cp,
                      profile_path_.Append(FILE_PATH_LITERAL("tor_data"))
                          .AsUTF8Unsafe());
    sovereignty::SovLogInfo(prefs_, "tor",
        "Tor ready — SOCKS5 port " + base::NumberToString(sp) +
        ", control port " + base::NumberToString(cp));

    for (auto& observer : observers_) {
      observer.OnTorReady(this);
    }
  } else {
    SetTorServiceStatus(prefs_, "failed");
    SetTorServiceInfo(prefs_, 0, 0, "");
    sovereignty::SovLogError(prefs_, "tor",
        "Tor failed to start — check that tor.exe is in the application directory");
    LogTorError(prefs_, "Tor SOCKS proxy failed to start or timed out");
  }
}

void TorService::OnBootstrapProgress(int percent) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  bootstrap_progress_ = percent;
  SetTorServiceStatus(prefs_, "bootstrapping " + base::NumberToString(percent) + "%");
  if (percent >= last_logged_bootstrap_progress_ + 10 || percent == 100) {
    last_logged_bootstrap_progress_ = percent;
    sovereignty::SovLogInfo(
        prefs_, "tor",
        "Bootstrap progress " + base::NumberToString(percent) + "%");
  }
  for (auto& observer : observers_) {
    observer.OnTorBootstrapProgress(percent);
  }
}

void TorService::LogProcessEvent(sovereignty::LogLevel level,
                                 const std::string& message,
                                 bool include_stack) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  if (!prefs_) {
    return;
  }

  if (include_stack && level == sovereignty::LogLevel::kError) {
    sovereignty::SovLogErrorWithStack(prefs_, "tor", message);
    return;
  }

  switch (level) {
    case sovereignty::LogLevel::kInfo:
      sovereignty::SovLogInfo(prefs_, "tor", message);
      break;
    case sovereignty::LogLevel::kWarning:
      sovereignty::SovLogWarn(prefs_, "tor", message);
      break;
    case sovereignty::LogLevel::kError:
      sovereignty::SovLogError(prefs_, "tor", message);
      break;
  }
}

network::mojom::URLLoaderFactory* TorService::GetOnionLoaderFactory(
    const std::string& onion_host) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);

  // Unified readiness check — same logic on Android and desktop.
  if (!is_ready_) {
    return nullptr;
  }

  EnsureOnionNetworkContext(onion_host);
  auto it = onion_contexts_.find(onion_host);
  if (it != onion_contexts_.end() && it->second.loader_factory.is_connected()) {
    return it->second.loader_factory.get();
  }
  return nullptr;
}

void TorService::EnsureOnionNetworkContext(const std::string& onion_host) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);

  auto& ctx = onion_contexts_[onion_host];
  if (ctx.loader_factory.is_connected() && ctx.network_context.is_connected()) {
    return;
  }

  const uint16_t port = socks_port();
  if (port == 0) return;

  auto params = network::mojom::NetworkContextParams::New();

  // --- Privacy isolation for onion traffic ---
  //
  // Each onion host gets its own NetworkContext with:
  //   - No HTTP cache (prevents disk forensics of onion browsing)
  //   - No persistent cookies (session-only, destroyed when context is)
  //   - No session cookie restoration from disk
  //   - No referrer headers (prevents onion-to-onion origin leaks)
  //   - No disk storage paths (fully in-memory)
  //   - SOCKS5 proxy with remote DNS (DNS queries go through Tor, not
  //     the system resolver — this is the SOCKS5 default in Chromium when
  //     using "socks5://" scheme, vs "socks4://" which resolves locally)
  //
  // This matches Tor Browser's isolation model: each first-party domain
  // gets an isolated container, and no state persists across sessions.

  params->http_cache_enabled = false;
  params->persist_session_cookies = false;
  params->restore_old_session_cookies = false;
  params->enable_referrers = false;

  // No file_paths → all storage is in-memory only. Cookies, HSTS, and
  // transport security state exist only for the lifetime of this context.
  // When the context is destroyed (Tor stop, browser shutdown, or eviction
  // from onion_contexts_), everything is gone.
  params->file_paths = nullptr;

  net::ProxyConfig proxy_config;
  proxy_config.proxy_rules().ParseFromString(
      "socks=socks5://127.0.0.1:" + base::NumberToString(port));
  params->initial_proxy_config = net::ProxyConfigWithAnnotation(
      proxy_config, kTorOnionProxyAnnotation);

  content::CreateNetworkContextInNetworkService(
      ctx.network_context.BindNewPipeAndPassReceiver(), std::move(params));

  auto factory_params = network::mojom::URLLoaderFactoryParams::New();
  factory_params->process_id = network::mojom::kBrowserProcessId;
  factory_params->is_trusted = true;
  factory_params->is_orb_enabled = false;

  GURL origin_url("http://" + onion_host);
  factory_params->isolation_info =
      net::IsolationInfo::CreateForInternalRequest(
          url::Origin::Create(origin_url));

  ctx.network_context->CreateURLLoaderFactory(
      ctx.loader_factory.BindNewPipeAndPassReceiver(),
      std::move(factory_params));
}

#if BUILDFLAG(IS_ANDROID)
void TorService::PollTorInProcess() {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  if (!tor_in_process_ || !tor_in_process_->is_running()) {
    if (startup_pending_) {
      // Tor exited before becoming ready.
      OnTorStartComplete(false);
    }
    return;
  }

  uint16_t sp = tor_in_process_->socks_port();
  if (sp > 0 && !is_ready_) {
    // Tor is ready.
    OnTorStartComplete(true);
    return;
  }

  // Keep polling.
  base::WeakPtr<TorService> weak_this = weak_factory_.GetWeakPtr();
  content::GetUIThreadTaskRunner({})->PostDelayedTask(
      FROM_HERE,
      base::BindOnce(&TorService::PollTorInProcess, weak_this),
      base::Seconds(1));
}
#endif  // BUILDFLAG(IS_ANDROID)

void TorService::AddObserver(Observer* observer) {
  observers_.AddObserver(observer);
}

void TorService::RemoveObserver(Observer* observer) {
  observers_.RemoveObserver(observer);
}

std::string TorService::CreateHiddenService(uint16_t local_port,
                                            uint16_t virtual_port) {
  if (!process_manager_ || !process_manager_->is_running()) {
    LOG(ERROR) << "Cannot create hidden service: Tor not running";
    return {};
  }

  uint16_t ctrl_port = process_manager_->control_port();
  if (ctrl_port == 0) {
    LOG(ERROR) << "Cannot create hidden service: no control port";
    return {};
  }

  base::FilePath cookie_path =
      profile_path_.Append(FILE_PATH_LITERAL("tor_data"))
          .Append(FILE_PATH_LITERAL("control_auth_cookie"));

  std::string cmd = "ADD_ONION NEW:BEST Port=" +
                    base::NumberToString(virtual_port) + ",127.0.0.1:" +
                    base::NumberToString(local_port);

  std::string response =
      tor::SendControlCommand(ctrl_port, cookie_path, cmd);

  size_t id_pos = response.find("ServiceID=");
  if (id_pos == std::string::npos) {
    LOG(ERROR) << "ADD_ONION failed: " << response;
    return {};
  }

  size_t end_pos = response.find("\r\n", id_pos);
  std::string service_id =
      response.substr(id_pos + 10, end_pos - (id_pos + 10));

  std::string onion_hostname = service_id + ".onion";
  LOG(INFO) << "Created hidden service: " << onion_hostname;
  return onion_hostname;
}

void TorService::DestroyHiddenService(const std::string& onion_hostname) {
  if (!process_manager_ || !process_manager_->is_running()) return;

  uint16_t ctrl_port = process_manager_->control_port();
  if (ctrl_port == 0) return;

  base::FilePath cookie_path =
      profile_path_.Append(FILE_PATH_LITERAL("tor_data"))
          .Append(FILE_PATH_LITERAL("control_auth_cookie"));

  std::string service_id = onion_hostname;
  if (service_id.size() > 6 &&
      service_id.substr(service_id.size() - 6) == ".onion") {
    service_id = service_id.substr(0, service_id.size() - 6);
  }

  std::string response =
      tor::SendControlCommand(ctrl_port, cookie_path, "DEL_ONION " + service_id);

  if (response.find("250") != std::string::npos) {
    LOG(INFO) << "Destroyed hidden service: " << onion_hostname;
  } else {
    LOG(ERROR) << "DEL_ONION failed: " << response;
  }
}

}  // namespace tor
