// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import './icons.html.js';
import 'chrome://resources/cr_elements/cr_icon/cr_icon.js';

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './control.css.js';
import {getHtml} from './control.html.js';

// A setting in the panel: its icon, the control and an arrow if there is a view
// with details.
export class ShieldsControlElement extends CrLitElement {
  static get is() {
    return 'shields-control';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      details: {type: Boolean},
      icon: {type: String},
      text: {type: Boolean, reflect: true},
    };
  }

  accessor details: boolean = false;
  accessor icon: string = '';
  // Whether the control is a text with a switch, and not a menu.
  accessor text: boolean = false;

  protected onDetailsClick() {
    this.fire('details-click');
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-control': ShieldsControlElement;
  }
}

customElements.define(ShieldsControlElement.is, ShieldsControlElement);
