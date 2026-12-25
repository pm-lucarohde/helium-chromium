// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './address_list.css.js';
import {getHtml} from './address_list.html.js';

// Blocked or allowed addresses, with an optional button for each of them.
export class ShieldsAddressListElement extends CrLitElement {
  static get is() {
    return 'shields-address-list';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      action: {type: String},
      addresses: {type: Array},
      heading: {type: String},
    };
  }

  accessor action: string = '';
  accessor addresses: string[] = [];
  accessor heading: string = '';

  protected onActionClick(e: Event) {
    const index = Number((e.currentTarget as HTMLElement).dataset['index']);
    this.fire('origin-action', new URL(this.addresses[index]!).origin);
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-address-list': ShieldsAddressListElement;
  }
}

customElements.define(ShieldsAddressListElement.is, ShieldsAddressListElement);
