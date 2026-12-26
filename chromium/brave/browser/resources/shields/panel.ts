// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import '/strings.m.js';
import 'chrome://resources/cr_elements/cr_icon/cr_icon.js';
import './control.js';
import './details.js';
import './icons.html.js';
import './menu.js';
import './switch.js';

import {getFaviconForPageURL} from 'chrome://resources/js/icon.js';
import {loadTimeData} from 'chrome://resources/js/load_time_data.js';
import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './panel.css.js';
import {getHtml} from './panel.html.js';
import type {FingerprintException, Site} from './shields_ui.mojom-webui.js';
import {PanelCallbackRouter, PanelHandlerFactory, PanelHandlerRemote} from './shields_ui.mojom-webui.js';

type View = 'main'|'requests'|'scripts'|'protections';

export class ShieldsPanelElement extends CrLitElement {
  static get is() {
    return 'shields-panel';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      expanded: {type: Boolean},
      loaded: {type: Boolean},
      site: {type: Object},
      view: {type: String},
    };
  }

  accessor expanded: boolean = localStorage.getItem('expanded') === 'true';
  accessor loaded: boolean = false;
  accessor site: Site|null = null;
  accessor view: View = 'main';

  private handler_: PanelHandlerRemote = new PanelHandlerRemote();
  private panel_: PanelCallbackRouter = new PanelCallbackRouter();

  override connectedCallback() {
    super.connectedCallback();
    this.panel_.onSiteChanged.addListener(() => this.update_());
    PanelHandlerFactory.getRemote().createPanelHandler(
        this.panel_.$.bindNewPipeAndPassRemote(),
        this.handler_.$.bindNewPipeAndPassReceiver());
    this.show_();
    // The page is kept for a while after the bubble was closed. It has to ask
    // for the bubble again every time.
    document.addEventListener('visibilitychange', () => {
      if (document.visibilityState === 'visible') {
        this.show_();
      }
    });
  }

  private async show_() {
    this.view = 'main';
    await this.update_();
    this.handler_.showUI();
  }

  private async update_() {
    this.site = (await this.handler_.getSite()).site;
    this.loaded = true;
    if (this.site) {
      this.style.setProperty('--window-height', `${this.site.windowHeight}px`);
    }
    await this.updateComplete;
  }

  // Most settings reload the page. That updates the panel only later.
  private change_(set: () => void) {
    set();
    this.update_();
  }

  // The text between the stars is bold.
  getState(): Array<{text: string, strong: boolean}> {
    const name = this.site!.managed ? 'managed' :
        this.site!.enabled          ? 'up' :
                                      'down';
    return loadTimeData.getString(name).split('*').map(
        (text, index) => ({text, strong: index % 2 === 1}));
  }

  getIconStyle(): string {
    return `background-image: ${
        getFaviconForPageURL(
            this.site!.url, /*isSyncedUrlForHistoryUi=*/ false, '', 20)}`;
  }

  hasProtections(): boolean {
    return this.site!.blockFingerprinting &&
        this.site!.fingerprintExceptions.length > 0;
  }

  hasScripts(): boolean {
    return this.site!.blockScripts && !this.site!.scriptsOverridden &&
        this.site!.blockedScripts.length + this.site!.allowedScripts.length > 0;
  }

  protected onAdBlockModeChange(e: CustomEvent<number>) {
    this.change_(() => this.handler_.setAdBlockMode(e.detail));
  }

  protected onHttpsModeChange(e: CustomEvent<number>) {
    this.change_(() => this.handler_.setHttpsMode(e.detail));
  }

  protected onCookieModeChange(e: CustomEvent<number>) {
    this.change_(() => this.handler_.setCookieMode(e.detail));
  }

  protected onProtectionChange(e: CustomEvent<FingerprintException>) {
    this.change_(
        () => this.handler_.setFingerprintException(
            e.detail.type, !e.detail.allowed));
  }

  protected onAllowScripts(e: CustomEvent<string[]>) {
    this.change_(() => this.handler_.allowScriptsOnce(e.detail));
  }

  protected onBlockScripts(e: CustomEvent<string[]>) {
    this.change_(() => this.handler_.blockScripts(e.detail));
  }

  protected onEnabledSwitchChange(e: CustomEvent<boolean>) {
    this.change_(() => this.handler_.setEnabled(e.detail));
  }

  protected onFingerprintingSwitchChange(e: CustomEvent<boolean>) {
    this.change_(() => this.handler_.setBlockFingerprinting(e.detail));
  }

  protected onScriptsSwitchChange(e: CustomEvent<boolean>) {
    this.change_(() => this.handler_.setBlockScripts(e.detail));
  }

  protected onForgetSwitchChange(e: CustomEvent<boolean>) {
    this.change_(() => this.handler_.setForgetOnClose(e.detail));
  }

  protected onAdvancedClick() {
    this.expanded = !this.expanded;
    localStorage.setItem('expanded', String(this.expanded));
  }

  protected onDetailsClick(e: Event) {
    this.view = (e.currentTarget as HTMLElement).dataset['view'] as View;
  }

  protected onBackClick() {
    this.view = 'main';
  }

  protected onShowElementsClick() {
    this.change_(() => this.handler_.showBlockedElements());
  }

  protected onListsClick() {
    this.handler_.openFilterLists();
  }

  protected onSettingsClick() {
    this.handler_.openSettings();
  }

  protected onLearnMoreClick() {
    this.handler_.openLearnMore();
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-panel': ShieldsPanelElement;
  }
}

customElements.define(ShieldsPanelElement.is, ShieldsPanelElement);
