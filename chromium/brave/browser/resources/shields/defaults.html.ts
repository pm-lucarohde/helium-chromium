// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsDefaultsElement} from './defaults.js';

export function getHtml(this: ShieldsDefaultsElement) {
  // clang-format off
  return html`<!--_html_template_start_-->
<h2>$i18n{defaults}</h2>
<p class="hint">$i18n{defaultsHint}</p>
<div class="card">
  <shields-row label="$i18n{trackers}" hint="$i18n{trackersHint}">
    <shields-select id="trackers" kind="trackers" label="$i18n{trackers}"
        .selected="${this.defaults.adBlockMode}"
        @mode-change="${this.onAdBlockModeChange}">
    </shields-select>
  </shields-row>
  <shields-row label="$i18n{https}">
    <shields-select id="https" kind="https" label="$i18n{https}"
        .selected="${this.defaults.httpsMode}"
        @mode-change="${this.onHttpsModeChange}">
    </shields-select>
  </shields-row>
  <shields-row label="$i18n{cookies}">
    <shields-select id="cookies" kind="cookies" label="$i18n{cookies}"
        .selected="${this.defaults.cookieMode}"
        @mode-change="${this.onCookieModeChange}">
    </shields-select>
  </shields-row>
</div>
${this.getSections().map(section => html`
  <h2>${section.title}</h2>
  <div class="card">
    ${section.toggles.map(item => html`
      <shields-row label="${item.label}" hint="${item.hint}">
        <cr-toggle id="${item.id}" aria-label="${item.label}"
            ?checked="${item.enabled}" data-toggle="${item.toggle}"
            @change="${this.onToggleChange}">
        </cr-toggle>
      </shields-row>`)}
  </div>`)}<!--_html_template_end_-->`;
  // clang-format on
}
