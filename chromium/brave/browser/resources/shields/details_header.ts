// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import './icons.html.js';
import 'chrome://resources/cr_elements/cr_icon/cr_icon.js';

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './details_header.css.js';
import {getHtml} from './details_header.html.js';

// The top of a view with details, with the way back to the panel.
export class ShieldsDetailsHeaderElement extends CrLitElement {
  static get is() {
    return 'shields-details-header';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      heading: {type: String},
      host: {type: String},
    };
  }

  accessor heading: string = '';
  accessor host: string = '';

  protected onBackClick() {
    this.fire('back-click');
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-details-header': ShieldsDetailsHeaderElement;
  }
}

customElements.define(
    ShieldsDetailsHeaderElement.is, ShieldsDetailsHeaderElement);
