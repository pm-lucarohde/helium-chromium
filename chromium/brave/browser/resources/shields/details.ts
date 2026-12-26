// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import './address_list.js';
import './details_header.js';
import './switch.js';

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './details.css.js';
import {getHtml} from './details.html.js';
import type {Site} from './shields_ui.mojom-webui.js';

// The views behind the arrows of the panel: what was blocked on the page.
export class ShieldsDetailsElement extends CrLitElement {
  static get is() {
    return 'shields-details';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      site: {type: Object},
      view: {type: String},
    };
  }

  accessor site!: Site;
  accessor view: 'requests'|'scripts'|'protections' = 'requests';

  getActiveCount(): number {
    return this.site.fingerprintExceptions.filter(item => !item.allowed).length;
  }

  protected onAllowAddressAction(e: CustomEvent<string>) {
    this.fire('allow-scripts', [e.detail]);
  }

  protected onAllowAllClick() {
    this.fire('allow-scripts', this.site.blockedScripts);
  }

  protected onBlockAddressAction(e: CustomEvent<string>) {
    this.fire('block-scripts', [e.detail]);
  }

  protected onBlockAllClick() {
    this.fire('block-scripts', this.site.allowedScripts);
  }

  protected onProtectionSwitchChange(e: Event) {
    const index = Number((e.currentTarget as HTMLElement).dataset['index']);
    this.fire('protection-change', this.site.fingerprintExceptions[index]);
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-details': ShieldsDetailsElement;
  }
}

customElements.define(ShieldsDetailsElement.is, ShieldsDetailsElement);
