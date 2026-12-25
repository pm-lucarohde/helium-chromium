// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsAddressListElement} from './address_list.js';

export function getHtml(this: ShieldsAddressListElement) {
  // clang-format off
  return html`<!--_html_template_start_-->${this.addresses.length > 0 ? html`
<h3>${this.heading}</h3>
<div id="list">
  ${this.addresses.map((address, index) => html`
    <div class="item">
      <span class="address" title="${address}">${address}</span>
      ${this.action ? html`
        <button data-index="${index}" @click="${this.onActionClick}">
          ${this.action}
        </button>` : nothing}
    </div>`)}
</div>` : nothing}<!--_html_template_end_-->`;
  // clang-format on
}
