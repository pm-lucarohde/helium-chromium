// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsDetailsHeaderElement} from './details_header.js';

export function getHtml(this: ShieldsDetailsHeaderElement) {
  // clang-format off
  return html`<!--_html_template_start_-->
<button id="back" aria-label="$i18n{back}" @click="${this.onBackClick}">
  <cr-icon icon="shields:arrow-left"></cr-icon>
</button>
<div id="text">
  <h2>${this.heading}</h2>
  <div id="host">${this.host}</div>
  <slot></slot>
</div><!--_html_template_end_-->`;
  // clang-format on
}
