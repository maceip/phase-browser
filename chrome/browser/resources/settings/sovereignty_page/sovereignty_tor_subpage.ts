// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import 'chrome://resources/cr_elements/cr_shared_style.css.js';
import '../controls/settings_toggle_button.js';
import '../settings_page/settings_subpage.js';
import '../settings_shared.css.js';

import {WebUiListenerMixin} from 'chrome://resources/cr_elements/web_ui_listener_mixin.js';
import {PolymerElement} from 'chrome://resources/polymer/v3_0/polymer/polymer_bundled.min.js';

import {routes} from '../route.js';
import {RouteObserverMixin} from '../router.js';
import type {Route} from '../router.js';

import {getTemplate} from './sovereignty_tor_subpage.html.js';
import type {SovereigntyLogEntry, SovereigntyTorState} from './sovereignty_browser_proxy.js';
import {SovereigntyBrowserProxyImpl} from './sovereignty_browser_proxy.js';

const SettingsSovereigntyTorSubpageElementBase =
    WebUiListenerMixin(RouteObserverMixin(PolymerElement));

export class SettingsSovereigntyTorSubpageElement extends
    SettingsSovereigntyTorSubpageElementBase {
  static get is() {
    return 'settings-sovereignty-tor-subpage';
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
      torEnabled_: {
        type: Boolean,
        value: false,
      },
      torStatus_: {
        type: String,
        value: 'not_started',
      },
      torAvailable_: {
        type: Boolean,
        value: false,
      },
      torSocksPort_: {
        type: Number,
        value: 0,
      },
      torControlPort_: {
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
  declare private torEnabled_: boolean;
  declare torStatus_: string;
  declare private torAvailable_: boolean;
  declare private torSocksPort_: number;
  declare private torControlPort_: number;
  declare private logEntries_: SovereigntyLogEntry[];
  private browserProxy_ = SovereigntyBrowserProxyImpl.getInstance();

  override connectedCallback() {
    super.connectedCallback();
    this.browserProxy_.getTorState().then(state => this.applyState_(state));
    this.addWebUiListener(
        'sovereignty-tor-state-changed',
        (state: SovereigntyTorState) => this.applyState_(state));
  }

  override disconnectedCallback() {
    super.disconnectedCallback();
  }

  override currentRouteChanged(newRoute: Route) {
    if (newRoute === routes.SOVEREIGNTY_TOR) {
      this.routePath = routes.SOVEREIGNTY_TOR.path;
    }
  }

  private applyState_(state: SovereigntyTorState) {
    this.torEnabled_ = state.enabled;
    this.torAvailable_ = state.available;
    this.torStatus_ = state.status || 'not_started';
    this.torSocksPort_ = state.socksPort;
    this.torControlPort_ = state.controlPort;
    this.logEntries_ = state.logEntries || [];
  }

  private getTorSublabel_(status: string): string {
    if (!this.torAvailable_) {
      return 'Tor service is unavailable in this build or profile.';
    }
    if (status === undefined || status === null ||
        status === 'not_started' || status === 'disabled') {
      return 'Route .onion traffic through the Tor network';
    }
    if (status === 'running') {
      return 'Connected to Tor network';
    }
    if (status === 'failed') {
      return 'Failed to connect';
    }
    if (status === 'stopped') {
      return 'Tor stopped';
    }
    if (status.startsWith('bootstrapping')) {
      return 'Connecting to Tor network...';
    }
    if (status === 'starting') {
      return 'Starting Tor...';
    }
    return status;
  }

  private getProgressClass_(status: string): string {
    if (status === undefined || status === null ||
        status === 'not_started' || status === 'disabled' ||
        status === 'stopped' || status === 'running') {
      return 'hidden';
    }
    return '';
  }

  private getProgressWidth_(status: string): number {
    if (status === undefined || status === null) {
      return 0;
    }
    if (status === 'running') {
      return 100;
    }
    if (status === 'starting') {
      return 2;
    }
    const match = status.match(/(\d+)%/);
    if (match !== null) {
      return parseInt(match[1], 10);
    }
    return 0;
  }

  private isTorRunning_(status: string): boolean {
    return status === 'running';
  }

  private onTorToggleChanged_(event: CustomEvent<boolean>) {
    this.torEnabled_ = !!event.detail;
    this.browserProxy_.setTorEnabled(this.torEnabled_);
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

  private getPortDisplay_(port: number): string {
    return port > 0 ? `${port}` : '—';
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'settings-sovereignty-tor-subpage': SettingsSovereigntyTorSubpageElement;
  }
}

customElements.define(
    SettingsSovereigntyTorSubpageElement.is,
    SettingsSovereigntyTorSubpageElement);
