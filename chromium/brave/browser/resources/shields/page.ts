// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import '/strings.m.js';
import './defaults.js';
import './filters.js';

import {ColorChangeUpdater} from 'chrome://resources/cr_components/color_change_listener/colors_css_updater.js';
import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {BrowserProxy} from './browser_proxy.js';
import {getCss} from './page.css.js';
import {getHtml} from './page.html.js';
import type {Defaults} from './shields_ui.mojom-webui.js';

// The settings on chrome://shields.
export class ShieldsPageElement extends CrLitElement {
  static get is() {
    return 'shields-page';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      defaults: {type: Object},
      showFilters: {type: Boolean},
    };
  }

  accessor defaults: Defaults|null = null;
  accessor showFilters: boolean = location.hash === '#filters';

  override connectedCallback() {
    super.connectedCallback();
    BrowserProxy.getInstance().page.onDefaultsChanged.addListener(
        () => this.load_());
    window.addEventListener('hashchange', () => {
      this.showFilters = location.hash === '#filters';
    });
    this.load_();
  }

  private async load_() {
    this.defaults =
        (await BrowserProxy.getInstance().handler.getDefaults()).defaults;
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-page': ShieldsPageElement;
  }
}

ColorChangeUpdater.forDocument().start();
customElements.define(ShieldsPageElement.is, ShieldsPageElement);
