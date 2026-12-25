// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {loadTimeData} from 'chrome://resources/js/load_time_data.js';
import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './select.css.js';
import {getHtml} from './select.html.js';
import {AdBlockMode, CookieMode, HttpsMode} from './shields_ui.mojom-webui.js';

// The values with the names of their strings.
const OPTIONS: Record<string, Array<[number, string]>> = {
  trackers: [
    [AdBlockMode.kAggressive, 'trackersAggressive'],
    [AdBlockMode.kStandard, 'trackersStandard'],
    [AdBlockMode.kAllow, 'trackersAllow'],
  ],
  https: [
    [HttpsMode.kStrict, 'httpsStrict'],
    [HttpsMode.kStandard, 'httpsStandard'],
    [HttpsMode.kDisabled, 'httpsDisabled'],
  ],
  cookies: [
    [CookieMode.kBlockCrossSite, 'cookiesCrossSite'],
    [CookieMode.kBlockAll, 'cookiesAll'],
    [CookieMode.kAllow, 'cookiesAllow'],
  ],
};

// The menu for one of the settings with more than two states.
export class ShieldsSelectElement extends CrLitElement {
  static get is() {
    return 'shields-select';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      disabled: {type: Boolean},
      kind: {type: String},
      label: {type: String},
      selected: {type: Number},
    };
  }

  accessor disabled: boolean = false;
  accessor kind: 'trackers'|'https'|'cookies' = 'trackers';
  accessor label: string = '';
  accessor selected: number = 0;

  getOptions(): Array<{value: number, text: string}> {
    return OPTIONS[this.kind]!.map(
        ([value, name]) => ({value, text: loadTimeData.getString(name)}));
  }

  protected onChange(e: Event) {
    this.selected = Number((e.target as HTMLSelectElement).value);
    this.fire('mode-change', this.selected);
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-select': ShieldsSelectElement;
  }
}

customElements.define(ShieldsSelectElement.is, ShieldsSelectElement);
