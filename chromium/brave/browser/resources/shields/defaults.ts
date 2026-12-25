// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import 'chrome://resources/cr_elements/cr_toggle/cr_toggle.js';
import './row.js';
import './select.js';

import {loadTimeData} from 'chrome://resources/js/load_time_data.js';
import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {BrowserProxy, NO_DEFAULTS} from './browser_proxy.js';
import {getHtml} from './defaults.html.js';
import {getCss} from './section.css.js';
import type {Defaults} from './shields_ui.mojom-webui.js';
import {Toggle} from './shields_ui.mojom-webui.js';

interface Section {
  title: string;
  // [toggle, label, hint], the texts are names of strings.
  toggles: Array<[Toggle, string, string?]>;
}

const SECTIONS: Section[] = [
  {
    title: 'privacy',
    toggles: [
      [Toggle.kBlockFingerprinting, 'fingerprinting', 'fingerprintingHint'],
      [Toggle.kReduceLanguage, 'reduceLanguage', 'reduceLanguageHint'],
      [Toggle.kForgetOnClose, 'forget', 'forgetHint'],
      [Toggle.kSkipBouncePages, 'debounce', 'debounceHint'],
      [Toggle.kDeAmp, 'deAmp', 'deAmpHint'],
      [Toggle.kBlockScripts, 'scripts', 'scriptsHint'],
    ],
  },
  {
    title: 'social',
    toggles: [
      [Toggle.kFacebookEmbeds, 'facebook'],
      [Toggle.kTwitterEmbeds, 'twitter'],
      [Toggle.kLinkedInEmbeds, 'linkedin'],
    ],
  },
  {
    title: 'interface',
    toggles: [
      [Toggle.kShowCount, 'count'],
      [Toggle.kPickElementInPrivate, 'pickPrivate', 'pickPrivateHint'],
    ],
  },
];

// The settings for sites without their own.
export class ShieldsDefaultsElement extends CrLitElement {
  static get is() {
    return 'shields-defaults';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      defaults: {type: Object},
    };
  }

  accessor defaults: Defaults = NO_DEFAULTS;

  private handler_ = BrowserProxy.getInstance().handler;

  getSections() {
    return SECTIONS.map(
        section => ({
          title: loadTimeData.getString(section.title),
          toggles: section.toggles.map(
              ([toggle, label, hint]) => ({
                id: label,
                toggle,
                label: loadTimeData.getString(label),
                hint: hint ? loadTimeData.getString(hint) : '',
                enabled: this.defaults.toggles.some(
                    state => state.toggle === toggle && state.enabled),
              })),
        }));
  }

  protected onAdBlockModeChange(e: CustomEvent<number>) {
    this.handler_.setAdBlockMode(e.detail);
  }

  protected onHttpsModeChange(e: CustomEvent<number>) {
    this.handler_.setHttpsMode(e.detail);
  }

  protected onCookieModeChange(e: CustomEvent<number>) {
    this.handler_.setCookieMode(e.detail);
  }

  protected onToggleChange(e: CustomEvent<boolean>) {
    const toggle = Number((e.currentTarget as HTMLElement).dataset['toggle']);
    this.handler_.setToggle(toggle, e.detail);
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-defaults': ShieldsDefaultsElement;
  }
}

customElements.define(ShieldsDefaultsElement.is, ShieldsDefaultsElement);
