// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * 'settings-sovereignty-page-index' is the index wrapper for the
 * sovereignty settings section, managing the main page and its subpages.
 */
import 'chrome://resources/cr_elements/cr_view_manager/cr_view_manager.js';
import './sovereignty_page.js';
import './sovereignty_tor_subpage.js';
import './sovereignty_ipfs_subpage.js';

import type {CrViewManagerElement} from 'chrome://resources/cr_elements/cr_view_manager/cr_view_manager.js';
import {PolymerElement} from 'chrome://resources/polymer/v3_0/polymer/polymer_bundled.min.js';

import {routes} from '../route.js';
import {RouteObserverMixin} from '../router.js';
import type {Route, SettingsRoutes} from '../router.js';
import type {SettingsPlugin} from '../settings_main/settings_plugin.js';
import {SearchableViewContainerMixin} from '../settings_page/searchable_view_container_mixin.js';

import {getTemplate} from './sovereignty_page_index.html.js';

export interface SettingsSovereigntyPageIndexElement {
  $: {
    viewManager: CrViewManagerElement,
  };
}

const SettingsSovereigntyPageIndexElementBase =
    SearchableViewContainerMixin(RouteObserverMixin(PolymerElement));

export class SettingsSovereigntyPageIndexElement extends
    SettingsSovereigntyPageIndexElementBase implements SettingsPlugin {
  static get is() {
    return 'settings-sovereignty-page-index';
  }

  static get template() {
    return getTemplate();
  }

  static get properties() {
    return {
      prefs: Object,

      routes_: {
        type: Object,
        value: () => routes,
      },
    };
  }

  declare prefs: {[key: string]: any};
  declare private routes_: SettingsRoutes;

  override currentRouteChanged(newRoute: Route, _oldRoute?: Route) {
    super.currentRouteChanged(newRoute, _oldRoute);

    queueMicrotask(() => {
      switch (newRoute) {
        case routes.SOVEREIGNTY:
        case routes.BASIC:
          this.$.viewManager.switchView(
              'parent', 'no-animation', 'no-animation');
          break;
        case routes.SOVEREIGNTY_TOR:
          this.$.viewManager.switchView(
              'tor', 'no-animation', 'no-animation');
          break;
        case routes.SOVEREIGNTY_IPFS:
          this.$.viewManager.switchView(
              'ipfs', 'no-animation', 'no-animation');
          break;
        default:
          break;
      }
    });
  }

  // SettingsPlugin implementation — delegate to the main page.
  override async searchContents(query: string) {
    const mainPage = this.shadowRoot!.querySelector(
        'settings-sovereignty-page');
    if (mainPage && 'searchContents' in mainPage) {
      return await (mainPage as any).searchContents(query);
    }
    return {canceled: false, didFindResults: false};
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'settings-sovereignty-page-index': SettingsSovereigntyPageIndexElement;
  }
}

customElements.define(
    SettingsSovereigntyPageIndexElement.is,
    SettingsSovereigntyPageIndexElement);
