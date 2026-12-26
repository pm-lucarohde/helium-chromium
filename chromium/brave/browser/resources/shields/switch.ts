// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './switch.css.js';
import {getHtml} from './switch.html.js';

// A switch in the look of the panel.
export class ShieldsSwitchElement extends CrLitElement {
  static get is() {
    return 'shields-switch';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      checked: {type: Boolean},
      disabled: {type: Boolean},
      label: {type: String},
      large: {type: Boolean, reflect: true},
    };
  }

  accessor checked: boolean = false;
  accessor disabled: boolean = false;
  accessor label: string = '';
  accessor large: boolean = false;

  protected onClick() {
    this.checked = !this.checked;
    this.fire('switch-change', this.checked);
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-switch': ShieldsSwitchElement;
  }
}

customElements.define(ShieldsSwitchElement.is, ShieldsSwitchElement);
