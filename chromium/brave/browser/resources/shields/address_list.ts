// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import './icons.html.js';
import 'chrome://resources/cr_elements/cr_icon/cr_icon.js';

import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCss} from './address_list.css.js';
import {getHtml} from './address_list.html.js';

interface Item {
  // `path` is an address below its site.
  kind: 'site'|'single'|'path'|'path first';
  text: string;
  address: string;
  expanded: boolean;
}

// Addresses grouped by site, with an optional button for each of them.
export class ShieldsAddressListElement extends CrLitElement {
  static get is() {
    return 'shields-address-list';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      action: {type: String},
      addresses: {type: Array},
      expanded_: {type: Object},
    };
  }

  accessor action: string = '';
  accessor addresses: string[] = [];
  private accessor expanded_: Set<string> = new Set();

  getItems(): Item[] {
    const sites = new Map<string, Set<string>>();
    for (const address of this.addresses) {
      const url = URL.parse(address);
      if (url) {
        const paths = sites.get(url.origin) ?? new Set();
        sites.set(url.origin, paths.add(url.pathname + url.search));
      }
    }
    return [...sites].flatMap(([site, set]): Item[] => {
      const paths = [...set];
      if (paths.length === 1) {
        const address = site + paths[0]!;
        return [{kind: 'single', text: address, address, expanded: false}];
      }
      const expanded = this.expanded_.has(site);
      const items = paths.map((path, index): Item => ({
                                kind: index === 0 ? 'path first' : 'path',
                                text: path,
                                address: site + path,
                                expanded: false,
                              }));
      return [
        {kind: 'site', text: site, address: site, expanded},
        ...(expanded ? items : []),
      ];
    });
  }

  private getAddress_(e: Event): string {
    return (e.currentTarget as HTMLElement).dataset['address']!;
  }

  protected onExpandClick(e: Event) {
    const site = this.getAddress_(e);
    const expanded = new Set(this.expanded_);
    if (!expanded.delete(site)) {
      expanded.add(site);
    }
    this.expanded_ = expanded;
  }

  protected onActionClick(e: Event) {
    this.fire('address-action', this.getAddress_(e));
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-address-list': ShieldsAddressListElement;
  }
}

customElements.define(ShieldsAddressListElement.is, ShieldsAddressListElement);
