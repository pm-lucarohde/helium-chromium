// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import './icons.html.js';
import 'chrome://resources/cr_elements/cr_icon/cr_icon.js';

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './menu.css.js';
import {getHtml} from './menu.html.js';
import type {OptionKind} from './options.js';
import {getOptions} from './options.js';

// The menu for a setting with more than two states, in the look of the panel.
export class ShieldsMenuElement extends CrLitElement {
  static get is() {
    return 'shields-menu';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      count: {type: Number},
      disabled: {type: Boolean},
      kind: {type: String},
      label: {type: String},
      selected: {type: Number},
    };
  }

  accessor count: number = 0;
  accessor disabled: boolean = false;
  accessor kind: OptionKind = 'trackers';
  accessor label: string = '';
  accessor selected: number = 0;

  getCount(): string {
    return this.count > 99 ? '99+' : String(this.count);
  }

  getOptions(): Array<{value: number, text: string}> {
    return getOptions(this.kind, /*panel=*/ true);
  }

  getText(): string {
    return this.getOptions().find(item => item.value === this.selected)?.text ??
        '';
  }

  protected onChange(e: Event) {
    this.fire(
        'mode-change', Number((e.currentTarget as HTMLSelectElement).value));
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-menu': ShieldsMenuElement;
  }
}

customElements.define(ShieldsMenuElement.is, ShieldsMenuElement);
