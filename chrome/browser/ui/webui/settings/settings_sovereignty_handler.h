// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_SETTINGS_SETTINGS_SOVEREIGNTY_HANDLER_H_
#define CHROME_BROWSER_UI_WEBUI_SETTINGS_SETTINGS_SOVEREIGNTY_HANDLER_H_

#include <string>
#include <string_view>

#include "base/memory/raw_ptr.h"
#include "base/values.h"
#include "chrome/browser/ui/webui/settings/settings_page_ui_handler.h"
#include "components/prefs/pref_change_registrar.h"

class Profile;

namespace settings {

class SovereigntyHandler : public SettingsPageUIHandler {
 public:
  explicit SovereigntyHandler(Profile* profile);
  SovereigntyHandler(const SovereigntyHandler&) = delete;
  SovereigntyHandler& operator=(const SovereigntyHandler&) = delete;
  ~SovereigntyHandler() override;

  void RegisterMessages() override;
  void OnJavascriptAllowed() override;
  void OnJavascriptDisallowed() override;

 private:
  void HandleGetSovereigntyLogEntries(const base::Value::List& args);
  void HandleClearSovereigntyLog(const base::Value::List& args);
  void HandleGetSovereigntyTorState(const base::Value::List& args);
  void HandleSetSovereigntyTorEnabled(const base::Value::List& args);
  void HandleGetSovereigntyIpfsState(const base::Value::List& args);
  void HandleSetSovereigntyIpfsDnslinkFallback(const base::Value::List& args);
  void HandleSetSovereigntyIpfsDiscoveryHttp(const base::Value::List& args);

  base::Value::List CreateLogEntries(std::string_view source_filter,
                                     size_t limit) const;
  base::Value::Dict CreateTorStateDict() const;
  base::Value::Dict CreateIpfsStateDict() const;
  void SendLogEntriesUpdate();
  void SendTorStateUpdate();
  void SendIpfsStateUpdate();
  void SendAllUpdates();
  void OnTorPrefChanged();
  void OnIpfsPrefChanged();
  void OnLogPrefChanged();

  raw_ptr<Profile> profile_;
  PrefChangeRegistrar pref_registrar_;
};

}  // namespace settings

#endif  // CHROME_BROWSER_UI_WEBUI_SETTINGS_SETTINGS_SOVEREIGNTY_HANDLER_H_
