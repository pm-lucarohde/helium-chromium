// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsRowElement} from './row.js';

export function getHtml(this: ShieldsRowElement) {
  // clang-format off
  return html`<!--_html_template_start_-->
<div id="text">
  <div id="label">${this.label}</div>
  ${this.hint ? html`<div id="hint">${this.hint}</div>` : nothing}
</div>
<slot></slot><!--_html_template_end_-->`;
  // clang-format on
}
