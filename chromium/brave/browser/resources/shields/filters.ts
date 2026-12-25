// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import 'chrome://resources/cr_elements/cr_button/cr_button.js';
import 'chrome://resources/cr_elements/cr_input/cr_input.js';
import 'chrome://resources/cr_elements/cr_textarea/cr_textarea.js';
import 'chrome://resources/cr_elements/cr_toggle/cr_toggle.js';
import './row.js';

import {loadTimeData} from 'chrome://resources/js/load_time_data.js';
import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {BrowserProxy, NO_DEFAULTS} from './browser_proxy.js';
import {getHtml} from './filters.html.js';
import {getCss} from './section.css.js';
import type {Defaults, FilterList, Scriptlet, Subscription} from './shields_ui.mojom-webui.js';
import {Toggle} from './shields_ui.mojom-webui.js';

// Returns a data attribute of the element with the listener.
function getData(e: Event, name: string): string {
  return (e.currentTarget as HTMLElement).dataset[name]!;
}

// Filter lists, own filters and own scriptlets.
export class ShieldsFiltersElement extends CrLitElement {
  static get is() {
    return 'shields-filters';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      customFilters: {type: String},
      customFiltersEdited: {type: Boolean},
      defaults: {type: Object},
      filterStatus: {type: String},
      lists: {type: Array},
      newUrl: {type: String},
      newUrlInvalid: {type: Boolean},
      query: {type: String},
      scriptletCode: {type: String},
      scriptletInvalid: {type: Boolean},
      scriptletName: {type: String},
      scriptletStatus: {type: String},
      scriptlets: {type: Array},
      subscriptions: {type: Array},
      updateStatus: {type: String},
      updating: {type: Boolean},
    };
  }

  accessor customFilters: string = '';
  accessor customFiltersEdited: boolean = false;
  accessor defaults: Defaults = NO_DEFAULTS;
  accessor filterStatus: string = '';
  accessor lists: FilterList[] = [];
  accessor newUrl: string = '';
  accessor newUrlInvalid: boolean = false;
  accessor query: string = '';
  accessor scriptletCode: string = '';
  accessor scriptletInvalid: boolean = false;
  accessor scriptletName: string = '';
  accessor scriptletStatus: string = '';
  accessor scriptlets: Scriptlet[] = [];
  accessor subscriptions: Subscription[] = [];
  accessor updateStatus: string = '';
  accessor updating: boolean = false;

  private handler_ = BrowserProxy.getInstance().handler;
  private listenerIds_: number[] = [];

  override connectedCallback() {
    super.connectedCallback();
    const page = BrowserProxy.getInstance().page;
    this.listenerIds_ = [
      page.onSubscriptionsChanged.addListener(() => this.loadSubscriptions_()),
      page.onCustomFiltersChanged.addListener(() => this.loadCustomFilters_()),
    ];
    this.loadLists_();
    this.loadSubscriptions_();
    this.loadCustomFilters_();
    this.loadScriptlets_();
  }

  override disconnectedCallback() {
    super.disconnectedCallback();
    const page = BrowserProxy.getInstance().page;
    this.listenerIds_.forEach(id => page.removeListener(id));
  }

  private async loadLists_() {
    const {lists} = await this.handler_.getFilterLists();
    // Enabled ones first, otherwise in the order of the catalog.
    this.lists = [
      ...lists.filter(list => list.enabled),
      ...lists.filter(list => !list.enabled),
    ];
  }

  private async loadSubscriptions_() {
    this.subscriptions =
        (await this.handler_.getSubscriptions()).subscriptions;
  }

  private async loadCustomFilters_() {
    const {filters} = await this.handler_.getCustomFilters();
    // The element picker or another page changed them. Don't lose the edits.
    if (!this.customFiltersEdited) {
      this.customFilters = filters;
    }
  }

  private async loadScriptlets_() {
    this.scriptlets = (await this.handler_.getScriptlets()).scriptlets;
  }

  getVisibleLists(): FilterList[] {
    const query = this.query.trim().toLowerCase();
    return this.lists.filter(
        list =>
            `${list.title} ${list.description}`.toLowerCase().includes(query));
  }

  getStatus(item: Subscription): string {
    if (item.failed) {
      return loadTimeData.getString('subscriptionFailed');
    }
    return item.lastUpdate || loadTimeData.getString('subscriptionPending');
  }

  isDeveloper(): boolean {
    return this.defaults.toggles.some(
        state => state.toggle === Toggle.kDeveloperMode && state.enabled);
  }

  protected onQueryValueChanged(e: CustomEvent<{value: string}>) {
    this.query = e.detail.value;
  }

  protected onListChange(e: CustomEvent<boolean>) {
    this.handler_.enableFilterList(getData(e, 'uuid'), e.detail);
  }

  protected async onUpdateClick() {
    this.updating = true;
    this.updateStatus = loadTimeData.getString('listsUpdating');
    const {success} = await this.handler_.updateFilterLists();
    this.updating = false;
    this.updateStatus =
        loadTimeData.getString(success ? 'listsUpdated' : 'listsFailed');
  }

  protected onNewUrlValueChanged(e: CustomEvent<{value: string}>) {
    this.newUrl = e.detail.value;
    this.newUrlInvalid = false;
  }

  protected async onAddSubscriptionClick() {
    const {valid} = await this.handler_.addSubscription(this.newUrl.trim());
    if (valid) {
      this.newUrl = '';
    }
    this.newUrlInvalid = !valid;
  }

  protected onSubscriptionChange(e: CustomEvent<boolean>) {
    this.handler_.enableSubscription(getData(e, 'url'), e.detail);
  }

  protected onRefreshClick(e: Event) {
    this.handler_.refreshSubscription(getData(e, 'url'));
  }

  protected onRemoveClick(e: Event) {
    this.handler_.removeSubscription(getData(e, 'url'));
  }

  protected onCustomFiltersValueChanged(e: CustomEvent<{value: string}>) {
    if (e.detail.value !== this.customFilters) {
      this.customFilters = e.detail.value;
      this.customFiltersEdited = true;
      this.filterStatus = '';
    }
  }

  protected async onSaveFiltersClick() {
    const {success} = await this.handler_.setCustomFilters(this.customFilters);
    this.customFiltersEdited = !success;
    this.filterStatus =
        loadTimeData.getString(success ? 'saved' : 'saveFailed');
  }

  protected onDeveloperChange(e: CustomEvent<boolean>) {
    this.handler_.setToggle(Toggle.kDeveloperMode, e.detail);
  }

  protected onScriptletNameValueChanged(e: CustomEvent<{value: string}>) {
    this.scriptletName = e.detail.value;
    this.scriptletInvalid = false;
  }

  protected onScriptletCodeValueChanged(e: CustomEvent<{value: string}>) {
    this.scriptletCode = e.detail.value;
  }

  protected async onSaveScriptletClick() {
    const name = this.scriptletName.trim();
    this.scriptletInvalid = !/^user-[ -~]+\.js$/.test(name);
    if (this.scriptletInvalid) {
      return;
    }
    const {success} =
        await this.handler_.saveScriptlet({name, code: this.scriptletCode});
    this.scriptletStatus =
        loadTimeData.getString(success ? 'saved' : 'saveFailed');
    if (success) {
      this.scriptletName = '';
      this.scriptletCode = '';
    }
    this.loadScriptlets_();
  }

  protected onEditClick(e: Event) {
    const scriptlet = this.scriptlets[Number(getData(e, 'index'))]!;
    this.scriptletName = scriptlet.name;
    this.scriptletCode = scriptlet.code;
    this.scriptletStatus = '';
  }

  protected async onRemoveScriptletClick(e: Event) {
    const scriptlet = this.scriptlets[Number(getData(e, 'index'))]!;
    await this.handler_.removeScriptlet(scriptlet.name);
    this.loadScriptlets_();
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'shields-filters': ShieldsFiltersElement;
  }
}

customElements.define(ShieldsFiltersElement.is, ShieldsFiltersElement);
