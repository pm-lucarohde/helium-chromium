// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsControlElement} from './control.js';

export function getHtml(this: ShieldsControlElement) {
  // clang-format off
  return html`<!--_html_template_start_-->
<cr-icon icon="shields:${this.icon}"></cr-icon>
<div id="content"><slot></slot></div>
<button id="details" ?data-hidden="${!this.details}"
    aria-label="$i18n{details}" @click="${this.onDetailsClick}">
  <cr-icon icon="shields:carat-right"></cr-icon>
</button><!--_html_template_end_-->`;
  // clang-format on
}
