// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import '/strings.m.js';
import 'chrome://resources/cr_elements/cr_expand_button/cr_expand_button.js';
import 'chrome://resources/cr_elements/cr_toggle/cr_toggle.js';
import './address_list.js';
import './row.js';
import './select.js';

import {ColorChangeUpdater} from 'chrome://resources/cr_components/color_change_listener/colors_css_updater.js';
import {loadTimeData} from 'chrome://resources/js/load_time_data.js';
import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './panel.css.js';
import {getHtml} from './panel.html.js';
import type {Site} from './shields_ui.mojom-webui.js';
import {PanelCallbackRouter, PanelHandlerFactory, PanelHandlerRemote} from './shields_ui.mojom-webui.js';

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
    };
  }

  accessor expanded: boolean = localStorage.getItem('expanded') === 'true';
  accessor loaded: boolean = false;
  accessor site: Site|null = null;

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
    await this.update_();
    this.handler_.showUI();
  }

  private async update_() {
    this.site = (await this.handler_.getSite()).site;
    this.loaded = true;
    await this.updateComplete;
  }

  // Most settings reload the page. That updates the panel only later.
  private change_(set: () => void) {
    set();
    this.update_();
  }

  getState(): string {
    return loadTimeData.getString(
        this.site!.managed     ? 'managed' :
            this.site!.enabled ? 'up' :
                                 'down');
  }

  getScriptsHint(): string {
    return this.site!.scriptsOverridden ?
        loadTimeData.getString('scriptsOverridden') :
        '';
  }

  hasExceptions(): boolean {
    return this.site!.blockFingerprinting &&
        this.site!.fingerprintExceptions.length > 0;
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

  protected onExceptionChange(e: CustomEvent<boolean>) {
    const type = Number((e.currentTarget as HTMLElement).dataset['type']);
    this.change_(
        () => this.handler_.setFingerprintException(type, e.detail));
  }

  protected onAllowOriginAction(e: CustomEvent<string>) {
    this.change_(() => this.handler_.allowScriptsOnce([e.detail]));
  }

  protected onBlockOriginAction(e: CustomEvent<string>) {
    this.change_(() => this.handler_.blockScripts([e.detail]));
  }

  protected onEnabledChange(e: CustomEvent<boolean>) {
    this.change_(() => this.handler_.setEnabled(e.detail));
  }

  protected onFingerprintingChange(e: CustomEvent<boolean>) {
    this.change_(() => this.handler_.setBlockFingerprinting(e.detail));
  }

  protected onScriptsChange(e: CustomEvent<boolean>) {
    this.change_(() => this.handler_.setBlockScripts(e.detail));
  }

  protected onForgetChange(e: CustomEvent<boolean>) {
    this.change_(() => this.handler_.setForgetOnClose(e.detail));
  }

  protected onExpandedChanged(e: CustomEvent<{value: boolean}>) {
    this.expanded = e.detail.value;
    localStorage.setItem('expanded', String(this.expanded));
  }

  protected onPickClick() {
    this.handler_.pickElement();
  }

  protected onShowElementsClick() {
    this.change_(() => this.handler_.showBlockedElements());
  }

  protected onSettingsClick() {
    this.handler_.openSettings();
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-panel': ShieldsPanelElement;
  }
}

ColorChangeUpdater.forDocument().start();
customElements.define(ShieldsPanelElement.is, ShieldsPanelElement);
