// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsSwitchElement} from './switch.js';

export function getHtml(this: ShieldsSwitchElement) {
  // clang-format off
  return html`<!--_html_template_start_-->
<button role="switch" aria-label="${this.label}"
    aria-checked="${this.checked ? 'true' : 'false'}"
    ?disabled="${this.disabled}" @click="${this.onClick}">
  <div id="knob"></div>
</button><!--_html_template_end_-->`;
  // clang-format on
}
