// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {OptionKind} from './options.js';
import {getOptions} from './options.js';
import {getCss} from './select.css.js';
import {getHtml} from './select.html.js';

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
  accessor kind: OptionKind = 'trackers';
  accessor label: string = '';
  accessor selected: number = 0;

  getOptions(): Array<{value: number, text: string}> {
    return getOptions(this.kind, /*panel=*/ false);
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
