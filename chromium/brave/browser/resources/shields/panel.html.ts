// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsPanelElement} from './panel.js';

export function getHtml(this: ShieldsPanelElement) {
  // clang-format off
  return html`<!--_html_template_start_-->${this.site ? html`
<div id="head">
  <div id="site">
    <div id="host" title="${this.site.host}">${this.site.host}</div>
    <div id="state">${this.getState()}</div>
  </div>
  <cr-toggle id="enabled" aria-label="$i18n{title}"
      ?checked="${this.site.enabled}" ?disabled="${this.site.managed}"
      @change="${this.onEnabledChange}">
  </cr-toggle>
</div>
${this.site.enabled ? html`
  <div id="count">
    <span id="number">${this.site.blockedCount}</span>
    <span>$i18n{blocked}</span>
  </div>
  <div class="hint">$i18n{breakHint}</div>
  <cr-expand-button id="expand" ?expanded="${this.expanded}"
      @expanded-changed="${this.onExpandedChanged}">
    $i18n{advanced}
  </cr-expand-button>
` : html`<div class="hint">$i18n{offHint}</div>`}
${this.site.enabled && this.expanded ? html`
<div id="controls">
  <shields-row label="$i18n{trackers}">
    <shields-select id="trackers" kind="trackers" label="$i18n{trackers}"
        .selected="${this.site.adBlockMode}" ?disabled="${this.site.managed}"
        @mode-change="${this.onAdBlockModeChange}">
    </shields-select>
  </shields-row>
  <shields-row label="$i18n{https}">
    <shields-select id="https" kind="https" label="$i18n{https}"
        .selected="${this.site.httpsMode}" ?disabled="${this.site.managed}"
        @mode-change="${this.onHttpsModeChange}">
    </shields-select>
  </shields-row>
  <shields-row label="$i18n{cookies}">
    <shields-select id="cookies" kind="cookies" label="$i18n{cookies}"
        .selected="${this.site.cookieMode}" ?disabled="${this.site.managed}"
        @mode-change="${this.onCookieModeChange}">
    </shields-select>
  </shields-row>
  <shields-row label="$i18n{fingerprinting}">
    <cr-toggle id="fingerprinting" aria-label="$i18n{fingerprinting}"
        ?checked="${this.site.blockFingerprinting}"
        ?disabled="${this.site.managed}"
        @change="${this.onFingerprintingChange}">
    </cr-toggle>
  </shields-row>
  <shields-row label="$i18n{scripts}" hint="${this.getScriptsHint()}">
    <cr-toggle id="scripts" aria-label="$i18n{scripts}"
        ?checked="${this.site.blockScripts}"
        ?disabled="${this.site.managed || this.site.scriptsOverridden}"
        @change="${this.onScriptsChange}">
    </cr-toggle>
  </shields-row>
  <shields-row label="$i18n{forget}" hint="$i18n{forgetHint}">
    <cr-toggle id="forget" aria-label="$i18n{forget}"
        ?checked="${this.site.forgetOnClose}" ?disabled="${this.site.managed}"
        @change="${this.onForgetChange}">
    </cr-toggle>
  </shields-row>
  ${this.hasExceptions() ? html`
    <h3>$i18n{exceptions}</h3>
    ${this.site.fingerprintExceptions.map(item => html`
      <shields-row label="${item.name}">
        <cr-toggle aria-label="${item.name}" ?checked="${item.allowed}"
            data-type="${item.type}" @change="${this.onExceptionChange}">
        </cr-toggle>
      </shields-row>`)}` : nothing}
  <shields-address-list heading="$i18n{blockedScripts}"
      action="$i18n{allowOnce}" .addresses="${this.site.blockedScripts}"
      @origin-action="${this.onAllowOriginAction}">
  </shields-address-list>
  <shields-address-list heading="$i18n{allowedScripts}"
      action="$i18n{blockAgain}" .addresses="${this.site.allowedScripts}"
      @origin-action="${this.onBlockOriginAction}">
  </shields-address-list>
  <shields-address-list heading="$i18n{blockedRequests}"
      .addresses="${this.site.blockedRequests}">
  </shields-address-list>
</div>` : nothing}
<div id="foot">
  ${this.site.hasBlockedElements ? html`
    <button id="showElements" class="link" @click="${this.onShowElementsClick}">
      $i18n{showElements}
    </button>` : html`
    <button id="pick" class="link" ?hidden="${!this.site.enabled}"
        @click="${this.onPickClick}">
      $i18n{pick}
    </button>`}
  <button id="settings" class="link" @click="${this.onSettingsClick}">
    $i18n{settings}
  </button>
</div>
` : html`<div id="empty" ?hidden="${!this.loaded}">$i18n{noSite}</div>`}<!--_html_template_end_-->`;
  // clang-format on
}
