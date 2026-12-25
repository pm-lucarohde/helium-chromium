// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsPageElement} from './page.js';

export function getHtml(this: ShieldsPageElement) {
  // clang-format off
  return html`<!--_html_template_start_-->${this.defaults ? html`
<h1>$i18n{title}</h1>
<nav>
  <a id="defaultsLink" href="#"
      aria-current="${this.showFilters ? nothing : 'page'}">
    $i18n{defaults}
  </a>
  <a id="filtersLink" href="#filters"
      aria-current="${this.showFilters ? 'page' : nothing}">
    $i18n{lists}
  </a>
</nav>
${this.showFilters ? html`
  <shields-filters .defaults="${this.defaults}"></shields-filters>` : html`
  <shields-defaults .defaults="${this.defaults}"></shields-defaults>`}
` : nothing}<!--_html_template_end_-->`;
  // clang-format on
}
