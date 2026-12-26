// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsDetailsElement} from './details.js';

export function getHtml(this: ShieldsDetailsElement) {
  // clang-format off
  return html`<!--_html_template_start_-->${this.view === 'requests' ? html`
<shields-details-header heading="$i18n{trackers} (${this.site.blockedRequests.length})"
    host="${this.site.host}">
</shields-details-header>
<shields-address-list class="scroll" .addresses="${this.site.blockedRequests}">
</shields-address-list>
` : html`${this.view === 'scripts' ? html`
<shields-details-header heading="$i18n{scriptsTitle}" host="${this.site.host}">
</shields-details-header>
<div class="scroll">
  ${this.site.allowedScripts.length > 0 ? html`
    <div class="heading allowed">
      $i18n{allowedScripts} (${this.site.allowedScripts.length})
      <button id="blockAll" class="link" @click="${this.onBlockAllClick}">
        $i18n{blockAll}
      </button>
    </div>
    <shields-address-list action="$i18n{blockAgain}"
        .addresses="${this.site.allowedScripts}"
        @address-action="${this.onBlockAddressAction}">
    </shields-address-list>` : nothing}
  ${this.site.blockedScripts.length > 0 ? html`
    <div class="heading blocked">
      $i18n{blockedScripts} (${this.site.blockedScripts.length})
      <button id="allowAll" class="link" @click="${this.onAllowAllClick}">
        $i18n{allowAll}
      </button>
    </div>
    <shields-address-list action="$i18n{allowOnce}"
        .addresses="${this.site.blockedScripts}"
        @address-action="${this.onAllowAddressAction}">
    </shields-address-list>` : nothing}
</div>
` : html`
<shields-details-header heading="$i18n{protections} (${this.getActiveCount()})"
    host="${this.site.host}">
  <div>$i18n{protectionsHint}</div>
</shields-details-header>
<div id="protections" class="scroll">
  ${this.site.fingerprintExceptions.map((item, index) => html`
    <div class="protection">
      ${item.name}
      <shields-switch label="${item.name}" .checked="${!item.allowed}"
          data-index="${index}"
          @switch-change="${this.onProtectionSwitchChange}">
      </shields-switch>
    </div>`)}
</div>`}`}<!--_html_template_end_-->`;
  // clang-format on
}
