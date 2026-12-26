// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsMenuElement} from './menu.js';

export function getHtml(this: ShieldsMenuElement) {
  // clang-format off
  return html`<!--_html_template_start_-->
<select aria-label="${this.label}" ?disabled="${this.disabled}"
    @change="${this.onChange}">
  <button>
    <span id="value">${this.getText()}</span>
    ${this.count > 0 ? html`
      <span id="count">${this.getCount()}</span>` : nothing}
    <cr-icon icon="shields:carat-down"></cr-icon>
  </button>
  ${this.getOptions().map(item => html`
    <option value="${item.value}" ?selected="${item.value === this.selected}">
      ${item.text}
    </option>`)}
</select><!--_html_template_end_-->`;
  // clang-format on
}
