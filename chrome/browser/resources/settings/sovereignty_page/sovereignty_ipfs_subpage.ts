// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * 'settings-sovereignty-ipfs-subpage' is the IPFS configuration subpage.
 */
import 'chrome://resources/cr_elements/cr_shared_style.css.js';
import '../controls/settings_toggle_button.js';
import '../settings_page/settings_subpage.js';
import '../settings_shared.css.js';

import {WebUiListenerMixin} from 'chrome://resources/cr_elements/web_ui_listener_mixin.js';
import {PolymerElement} from 'chrome://resources/polymer/v3_0/polymer/polymer_bundled.min.js';

import {routes} from '../route.js';
import {RouteObserverMixin} from '../router.js';
import type {Route} from '../router.js';

import {getTemplate} from './sovereignty_ipfs_subpage.html.js';
import type {SovereigntyIpfsState, SovereigntyLogEntry} from './sovereignty_browser_proxy.js';
import {SovereigntyBrowserProxyImpl} from './sovereignty_browser_proxy.js';

const SettingsSovereigntyIpfsSubpageElementBase =
    WebUiListenerMixin(RouteObserverMixin(PolymerElement));

export class SettingsSovereigntyIpfsSubpageElement extends
    SettingsSovereigntyIpfsSubpageElementBase {
  static get is() {
    return 'settings-sovereignty-ipfs-subpage';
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

      routePath: {
        type: String,
        value: '',
      },
      dnslinkFallback_: {
        type: Boolean,
        value: false,
      },
      discoveryHttp_: {
        type: Boolean,
        value: false,
      },
      discoveryRate_: {
        type: Number,
        value: 0,
      },
      logEntries_: {
        type: Array,
        value: () => [],
      },
    };
  }

  declare prefs: {[key: string]: any};
  declare routePath: string;
  declare private dnslinkFallback_: boolean;
  declare private discoveryHttp_: boolean;
  declare private discoveryRate_: number;
  declare private logEntries_: SovereigntyLogEntry[];
  private browserProxy_ = SovereigntyBrowserProxyImpl.getInstance();

  override connectedCallback() {
    super.connectedCallback();
    this.browserProxy_.getIpfsState().then(state => this.applyState_(state));
    this.addWebUiListener(
        'sovereignty-ipfs-state-changed',
        (state: SovereigntyIpfsState) => this.applyState_(state));
  }

  override disconnectedCallback() {
    super.disconnectedCallback();
  }

  override currentRouteChanged(newRoute: Route) {
    if (newRoute === routes.SOVEREIGNTY_IPFS) {
      this.routePath = routes.SOVEREIGNTY_IPFS.path;
    }
  }

  private applyState_(state: SovereigntyIpfsState) {
    this.dnslinkFallback_ = state.dnslinkFallback;
    this.discoveryHttp_ = state.discoveryHttp;
    this.discoveryRate_ = state.discoveryRate;
    this.logEntries_ = state.logEntries || [];
  }

  private onDnslinkFallbackChanged_(event: CustomEvent<boolean>) {
    this.dnslinkFallback_ = !!event.detail;
    this.browserProxy_.setIpfsDnslinkFallback(this.dnslinkFallback_);
  }

  private onDiscoveryHttpChanged_(event: CustomEvent<boolean>) {
    this.discoveryHttp_ = !!event.detail;
    this.browserProxy_.setIpfsDiscoveryHttp(this.discoveryHttp_);
  }

  private hasLogEntries_(): boolean {
    return this.logEntries_.length > 0;
  }

  private formatTimestamp_(ts: number): string {
    if (!ts) {
      return '';
    }
    const d = new Date(ts * 1000);
    const pad = (n: number) => n.toString().padStart(2, '0');
    return `${pad(d.getHours())}:${pad(d.getMinutes())}:${pad(d.getSeconds())}`;
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'settings-sovereignty-ipfs-subpage': SettingsSovereigntyIpfsSubpageElement;
  }
}

customElements.define(
    SettingsSovereigntyIpfsSubpageElement.is,
    SettingsSovereigntyIpfsSubpageElement);
