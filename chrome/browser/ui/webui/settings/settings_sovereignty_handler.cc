// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/settings/settings_sovereignty_handler.h"

#include <string_view>

#include "base/check.h"
#include "base/functional/bind.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "components/sovereignty/sovereignty_log.h"
#include "components/tor/tor_service.h"
#include "content/public/browser/web_ui.h"

namespace {

constexpr char kTorStatusPref[] = "sovereignty.tor.status";
constexpr char kTorSocksPortPref[] = "sovereignty.tor.socks_port";
constexpr char kTorControlPortPref[] = "sovereignty.tor.control_port";

constexpr char kIpfsDnslinkFallbackPref[] =
    "sovereignty.ipfs.dnslink.fallback_to_gateway";
constexpr char kIpfsDiscoveryHttpPref[] = "sovereignty.ipfs.discovery.http";
constexpr char kIpfsDiscoveryRatePref[] = "sovereignty.ipfs.discovery.rate";

constexpr std::string_view kTorLogSource = "tor";
constexpr std::string_view kIpfsLogSource = "ipfs";

}  // namespace

namespace settings {

SovereigntyHandler::SovereigntyHandler(Profile* profile) : profile_(profile) {
  CHECK(profile_);
}

SovereigntyHandler::~SovereigntyHandler() = default;

void SovereigntyHandler::RegisterMessages() {
  web_ui()->RegisterMessageCallback(
      "getSovereigntyLogEntries",
      base::BindRepeating(&SovereigntyHandler::HandleGetSovereigntyLogEntries,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "clearSovereigntyLog",
      base::BindRepeating(&SovereigntyHandler::HandleClearSovereigntyLog,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "getSovereigntyTorState",
      base::BindRepeating(&SovereigntyHandler::HandleGetSovereigntyTorState,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "setSovereigntyTorEnabled",
      base::BindRepeating(&SovereigntyHandler::HandleSetSovereigntyTorEnabled,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "getSovereigntyIpfsState",
      base::BindRepeating(&SovereigntyHandler::HandleGetSovereigntyIpfsState,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "setSovereigntyIpfsDnslinkFallback",
      base::BindRepeating(
          &SovereigntyHandler::HandleSetSovereigntyIpfsDnslinkFallback,
          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "setSovereigntyIpfsDiscoveryHttp",
      base::BindRepeating(
          &SovereigntyHandler::HandleSetSovereigntyIpfsDiscoveryHttp,
          base::Unretained(this)));
}

void SovereigntyHandler::OnJavascriptAllowed() {
  pref_registrar_.Init(profile_->GetPrefs());
  pref_registrar_.Add(
      sovereignty::kSovereigntyLog,
      base::BindRepeating(&SovereigntyHandler::OnLogPrefChanged,
                          base::Unretained(this)));
  pref_registrar_.Add(
      tor::GetTorEnabledPrefName(),
      base::BindRepeating(&SovereigntyHandler::OnTorPrefChanged,
                          base::Unretained(this)));
  pref_registrar_.Add(
      kTorStatusPref,
      base::BindRepeating(&SovereigntyHandler::OnTorPrefChanged,
                          base::Unretained(this)));
  pref_registrar_.Add(
      kTorSocksPortPref,
      base::BindRepeating(&SovereigntyHandler::OnTorPrefChanged,
                          base::Unretained(this)));
  pref_registrar_.Add(
      kTorControlPortPref,
      base::BindRepeating(&SovereigntyHandler::OnTorPrefChanged,
                          base::Unretained(this)));
  pref_registrar_.Add(
      kIpfsDnslinkFallbackPref,
      base::BindRepeating(&SovereigntyHandler::OnIpfsPrefChanged,
                          base::Unretained(this)));
  pref_registrar_.Add(
      kIpfsDiscoveryHttpPref,
      base::BindRepeating(&SovereigntyHandler::OnIpfsPrefChanged,
                          base::Unretained(this)));
  pref_registrar_.Add(
      kIpfsDiscoveryRatePref,
      base::BindRepeating(&SovereigntyHandler::OnIpfsPrefChanged,
                          base::Unretained(this)));
}

void SovereigntyHandler::OnJavascriptDisallowed() {
  pref_registrar_.RemoveAll();
}

void SovereigntyHandler::HandleGetSovereigntyLogEntries(
    const base::Value::List& args) {
  CHECK_EQ(1u, args.size());
  AllowJavascript();
  ResolveJavascriptCallback(args[0], CreateLogEntries(std::string_view(), 200));
}

void SovereigntyHandler::HandleClearSovereigntyLog(const base::Value::List& args) {
  CHECK_EQ(1u, args.size());
  AllowJavascript();
  sovereignty::SovLogClear(profile_->GetPrefs());
  SendAllUpdates();
  ResolveJavascriptCallback(args[0], base::Value());
}

void SovereigntyHandler::HandleGetSovereigntyTorState(
    const base::Value::List& args) {
  CHECK_EQ(1u, args.size());
  AllowJavascript();
  ResolveJavascriptCallback(args[0], CreateTorStateDict());
}

void SovereigntyHandler::HandleSetSovereigntyTorEnabled(
    const base::Value::List& args) {
  CHECK_EQ(2u, args.size());
  AllowJavascript();
  profile_->GetPrefs()->SetBoolean(tor::GetTorEnabledPrefName(), args[1].GetBool());
  ResolveJavascriptCallback(args[0], base::Value());
}

void SovereigntyHandler::HandleGetSovereigntyIpfsState(
    const base::Value::List& args) {
  CHECK_EQ(1u, args.size());
  AllowJavascript();
  ResolveJavascriptCallback(args[0], CreateIpfsStateDict());
}

void SovereigntyHandler::HandleSetSovereigntyIpfsDnslinkFallback(
    const base::Value::List& args) {
  CHECK_EQ(2u, args.size());
  AllowJavascript();
  profile_->GetPrefs()->SetBoolean(kIpfsDnslinkFallbackPref, args[1].GetBool());
  ResolveJavascriptCallback(args[0], base::Value());
}

void SovereigntyHandler::HandleSetSovereigntyIpfsDiscoveryHttp(
    const base::Value::List& args) {
  CHECK_EQ(2u, args.size());
  AllowJavascript();
  profile_->GetPrefs()->SetBoolean(kIpfsDiscoveryHttpPref, args[1].GetBool());
  ResolveJavascriptCallback(args[0], base::Value());
}

base::Value::List SovereigntyHandler::CreateLogEntries(
    std::string_view source_filter,
    size_t limit) const {
  base::Value::List filtered;
  const base::Value::List& entries =
      profile_->GetPrefs()->GetList(sovereignty::kSovereigntyLog);

  for (auto it = entries.rbegin(); it != entries.rend(); ++it) {
    if (!it->is_dict()) {
      continue;
    }
    const base::Value::Dict& entry = it->GetDict();
    const std::string* src = entry.FindString("src");
    if (!source_filter.empty() && (!src || *src != source_filter)) {
      continue;
    }
    filtered.Append(entry.Clone());
    if (filtered.size() >= limit) {
      break;
    }
  }
  return filtered;
}

base::Value::Dict SovereigntyHandler::CreateTorStateDict() const {
  PrefService* prefs = profile_->GetPrefs();
  base::Value::Dict state;
  state.Set("enabled", prefs->GetBoolean(tor::GetTorEnabledPrefName()));
  state.Set("available", tor::TorService::FromBrowserContext(profile_) != nullptr);
  state.Set("status", prefs->GetString(kTorStatusPref));
  state.Set("socksPort", prefs->GetInteger(kTorSocksPortPref));
  state.Set("controlPort", prefs->GetInteger(kTorControlPortPref));
  state.Set("logEntries", CreateLogEntries(kTorLogSource, 20));
  return state;
}

base::Value::Dict SovereigntyHandler::CreateIpfsStateDict() const {
  PrefService* prefs = profile_->GetPrefs();
  base::Value::Dict state;
  state.Set("dnslinkFallback", prefs->GetBoolean(kIpfsDnslinkFallbackPref));
  state.Set("discoveryHttp", prefs->GetBoolean(kIpfsDiscoveryHttpPref));
  state.Set("discoveryRate", prefs->GetInteger(kIpfsDiscoveryRatePref));
  state.Set("logEntries", CreateLogEntries(kIpfsLogSource, 20));
  return state;
}

void SovereigntyHandler::SendLogEntriesUpdate() {
  FireWebUIListener("sovereignty-log-changed",
                    CreateLogEntries(std::string_view(), 200));
}

void SovereigntyHandler::SendTorStateUpdate() {
  FireWebUIListener("sovereignty-tor-state-changed", CreateTorStateDict());
}

void SovereigntyHandler::SendIpfsStateUpdate() {
  FireWebUIListener("sovereignty-ipfs-state-changed", CreateIpfsStateDict());
}

void SovereigntyHandler::SendAllUpdates() {
  SendLogEntriesUpdate();
  SendTorStateUpdate();
  SendIpfsStateUpdate();
}

void SovereigntyHandler::OnTorPrefChanged() {
  SendTorStateUpdate();
}

void SovereigntyHandler::OnIpfsPrefChanged() {
  SendIpfsStateUpdate();
}

void SovereigntyHandler::OnLogPrefChanged() {
  SendAllUpdates();
}

}  // namespace settings
