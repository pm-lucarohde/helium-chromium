// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsAddressListElement} from './address_list.js';

export function getHtml(this: ShieldsAddressListElement) {
  // clang-format off
  return html`<!--_html_template_start_-->
${this.getItems().map(item => html`
  <div class="item ${item.kind}">
    ${item.kind === 'site' ? html`
      <button class="expand" aria-label="${item.text}"
          aria-expanded="${item.expanded ? 'true' : 'false'}"
          data-address="${item.address}" @click="${this.onExpandClick}">
        <cr-icon icon="shields:${item.expanded ? 'minus' : 'plus-add'}">
        </cr-icon>
      </button>` : html`<cr-icon icon="shields:dot"></cr-icon>`}
    <span class="address" title="${item.address}">${item.text}</span>
    ${this.action ? html`
      <button class="action" data-address="${item.address}"
          @click="${this.onActionClick}">
        ${this.action}
      </button>` : nothing}
  </div>`)}<!--_html_template_end_-->`;
  // clang-format on
}
