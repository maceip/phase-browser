// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * 'settings-sovereignty-page' is the settings page for sovereignty features
 * including Tor and IPFS.
 */
import 'chrome://resources/cr_elements/cr_button/cr_button.js';
import 'chrome://resources/cr_elements/cr_icon/cr_icon.js';
import 'chrome://resources/cr_elements/cr_link_row/cr_link_row.js';
import 'chrome://resources/cr_elements/cr_shared_style.css.js';
import '../i18n_setup.js';
import '../settings_page/settings_section.js';
import '../settings_shared.css.js';

import {WebUiListenerMixin} from 'chrome://resources/cr_elements/web_ui_listener_mixin.js';
import {PolymerElement} from 'chrome://resources/polymer/v3_0/polymer/polymer_bundled.min.js';

import {getSearchManager} from '../search_settings.js';
import type {SettingsPlugin} from '../settings_main/settings_plugin.js';
import {routes} from '../route.js';
import {Router} from '../router.js';

import {getTemplate} from './sovereignty_page.html.js';
import type {SovereigntyLogEntry} from './sovereignty_browser_proxy.js';
import {SovereigntyBrowserProxyImpl} from './sovereignty_browser_proxy.js';

const SettingsSovereigntyPageElementBase =
    WebUiListenerMixin(PolymerElement);

export class SettingsSovereigntyPageElement extends
    SettingsSovereigntyPageElementBase implements SettingsPlugin {
  static get is() {
    return 'settings-sovereignty-page';
  }

  static get template() {
    return getTemplate();
  }

  static get properties() {
    return {
      prefs: {
        type: Object,
        notify: true,
      },
      logExpanded_: {
        type: Boolean,
        value: false,
      },
      logEntries_: {
        type: Array,
        value: () => [],
      },
    };
  }

  declare prefs: {[key: string]: any};
  declare private logExpanded_: boolean;
  declare private logEntries_: SovereigntyLogEntry[];
  private browserProxy_ = SovereigntyBrowserProxyImpl.getInstance();

  override connectedCallback() {
    super.connectedCallback();
    this.browserProxy_.getLogEntries().then(
        entries => this.logEntries_ = [...entries].reverse());
    this.addWebUiListener('sovereignty-log-changed', (entries: SovereigntyLogEntry[]) => {
      this.logEntries_ = [...entries].reverse();
    });
  }

  override disconnectedCallback() {
    super.disconnectedCallback();
  }

  private onTorClick_() {
    Router.getInstance().navigateTo(routes.SOVEREIGNTY_TOR);
  }

  private onIpfsClick_() {
    Router.getInstance().navigateTo(routes.SOVEREIGNTY_IPFS);
  }


  private toggleLog_() {
    this.logExpanded_ = !this.logExpanded_;
    if (this.logExpanded_) {
      this.browserProxy_.getLogEntries().then(
          entries => this.logEntries_ = [...entries].reverse());
    }
  }

  private hasLogEntries_(): boolean {
    return this.logEntries_.length > 0;
  }

  private formatTimestamp_(ts: number): string {
    if (!ts) return '';
    const d = new Date(ts * 1000);
    const pad = (n: number) => n.toString().padStart(2, '0');
    return `${pad(d.getHours())}:${pad(d.getMinutes())}:${pad(d.getSeconds())}`;
  }

  private clearLog_() {
    this.browserProxy_.clearLog().then(() => {
      this.logEntries_ = [];
    });
  }

  // SettingsPlugin implementation
  async searchContents(query: string) {
    const searchRequest = await getSearchManager().search(query, this);
    return searchRequest.getSearchResult();
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'settings-sovereignty-page': SettingsSovereigntyPageElement;
  }
}

customElements.define(
    SettingsSovereigntyPageElement.is, SettingsSovereigntyPageElement);
