// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsPanelElement} from './panel.js';

export function getHtml(this: ShieldsPanelElement) {
  // clang-format off
  return html`<!--_html_template_start_-->${!this.site ? html`
<div id="empty" ?hidden="${!this.loaded}">$i18n{noSite}</div>
` : html`${this.view !== 'main' ? html`
<shields-details .site="${this.site}" view="${this.view}"
    @back-click="${this.onBackClick}"
    @allow-scripts="${this.onAllowScripts}"
    @block-scripts="${this.onBlockScripts}"
    @protection-change="${this.onProtectionChange}">
</shields-details>
` : html`
<div id="card" ?data-off="${!this.site.enabled}">
  <div id="site">
    <div id="icon"><div style="${this.getIconStyle()}"></div></div>
    <div id="names">
      <h1 id="host" title="${this.site.host}"><bdi>${this.site.host}</bdi></h1>
      <div id="state">${this.getState().map(part =>
          html`<span ?data-strong="${part.strong}">${part.text}</span>`)}</div>
    </div>
    <shields-switch id="enabled" large label="$i18n{title}"
        .checked="${this.site.enabled}" ?disabled="${this.site.managed}"
        @switch-change="${this.onEnabledSwitchChange}">
    </shields-switch>
  </div>
  <div id="box">${this.site.enabled ? html`
    <span id="number">${this.site.blockedCount}</span>
    <span>$i18n{blocked}</span>` : html`<span>$i18n{offHint}</span>`}
  </div>
</div>
${this.site.enabled ? html`
  <button id="advanced" aria-expanded="${this.expanded ? 'true' : 'false'}"
      @click="${this.onAdvancedClick}">
    <cr-icon icon="shields:settings"></cr-icon>
    <span>$i18n{advanced}</span>
    <cr-icon icon="shields:${this.expanded ? 'carat-up' : 'carat-down'}">
    </cr-icon>
  </button>` : nothing}
${this.site.enabled && this.expanded ? html`
<div id="controls" class="scroll">
  <shields-control icon="hand-raised"
      ?details="${this.site.blockedRequests.length > 0}" data-view="requests"
      @details-click="${this.onDetailsClick}">
    <shields-menu id="trackers" kind="trackers" label="$i18n{trackers}"
        count="${this.site.blockedRequests.length}"
        .selected="${this.site.adBlockMode}" ?disabled="${this.site.managed}"
        @mode-change="${this.onAdBlockModeChange}">
    </shields-menu>
  </shields-control>
  <shields-control icon="lock-dots">
    <shields-menu id="https" kind="https" label="$i18n{https}"
        .selected="${this.site.httpsMode}" ?disabled="${this.site.managed}"
        @mode-change="${this.onHttpsModeChange}">
    </shields-menu>
  </shields-control>
  <shields-control icon="code" text ?details="${this.hasScripts()}"
      data-view="scripts" @details-click="${this.onDetailsClick}">
    <div>
      $i18n{scripts}
      ${this.site.scriptsOverridden ? html`
        <div class="note">$i18n{scriptsOverridden}</div>` : nothing}
    </div>
    <shields-switch id="scripts" label="$i18n{scripts}"
        .checked="${this.site.blockScripts}"
        ?disabled="${this.site.managed || this.site.scriptsOverridden}"
        @switch-change="${this.onScriptsSwitchChange}">
    </shields-switch>
  </shields-control>
  <shields-control icon="biometric-login" text
      ?details="${this.hasProtections()}" data-view="protections"
      @details-click="${this.onDetailsClick}">
    $i18n{fingerprinting}
    <shields-switch id="fingerprinting" label="$i18n{fingerprinting}"
        .checked="${this.site.blockFingerprinting}" ?disabled="${this.site.managed}"
        @switch-change="${this.onFingerprintingSwitchChange}">
    </shields-switch>
  </shields-control>
  <shields-control icon="cookie">
    <shields-menu id="cookies" kind="cookies" label="$i18n{cookies}"
        .selected="${this.site.cookieMode}" ?disabled="${this.site.managed}"
        @mode-change="${this.onCookieModeChange}">
    </shields-menu>
  </shields-control>
  <shields-control icon="broom" text>
    $i18n{panelForget}
    <shields-switch id="forget" label="$i18n{panelForget}"
        .checked="${this.site.forgetOnClose}" ?disabled="${this.site.managed}"
        @switch-change="${this.onForgetSwitchChange}">
    </shields-switch>
  </shields-control>
  ${this.site.hasBlockedElements ? html`
    <shields-control icon="disable-outline" text>
      <div>
        $i18n{blockedElements}<br>
        <button id="showElements" class="link"
            @click="${this.onShowElementsClick}">
          $i18n{showElements}
        </button>
      </div>
    </shields-control>` : nothing}
</div>` : nothing}
${!this.site.enabled || this.expanded ? html`
<div id="actions">
  <button id="lists" @click="${this.onListsClick}">$i18n{lists}</button>
  <button id="settings" @click="${this.onSettingsClick}">
    $i18n{globalSettings}
  </button>
</div>` : nothing}
${this.site.enabled ? html`
<div id="foot" class="note">
  $i18n{breakHint}<br>
  $i18n{privacyNote}
  <button id="learnMore" class="link" @click="${this.onLearnMoreClick}">
    $i18n{learnMore}
  </button>
</div>` : nothing}`}`}<!--_html_template_end_-->`;
  // clang-format on
}
