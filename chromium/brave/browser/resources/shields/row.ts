// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './row.css.js';
import {getHtml} from './row.html.js';

// A setting: text on the left, its control on the right.
export class ShieldsRowElement extends CrLitElement {
  static get is() {
    return 'shields-row';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      label: {type: String},
      hint: {type: String},
    };
  }

  accessor label: string = '';
  accessor hint: string = '';
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-row': ShieldsRowElement;
  }
}

customElements.define(ShieldsRowElement.is, ShieldsRowElement);
