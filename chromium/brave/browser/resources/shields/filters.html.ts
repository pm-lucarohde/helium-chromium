// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ShieldsFiltersElement} from './filters.js';

export function getHtml(this: ShieldsFiltersElement) {
  // clang-format off
  return html`<!--_html_template_start_-->
<h2>$i18n{lists}</h2>
<p class="hint">$i18n{listsHint}</p>
<div class="actions">
  <cr-input id="search" type="search" placeholder="$i18n{listsSearch}"
      .value="${this.query}" @value-changed="${this.onQueryValueChanged}">
  </cr-input>
  <span class="status" role="status">${this.updateStatus}</span>
  <cr-button id="update" ?disabled="${this.updating}"
      @click="${this.onUpdateClick}">
    $i18n{listsUpdate}
  </cr-button>
</div>
<div id="lists" class="card">
  ${this.getVisibleLists().map(list => html`
    <shields-row label="${list.title}" hint="${list.description}">
      <cr-toggle aria-label="${list.title}" ?checked="${list.enabled}"
          data-uuid="${list.uuid}" @change="${this.onListChange}">
      </cr-toggle>
    </shields-row>`)}
</div>

<h2>$i18n{subscriptions}</h2>
<div class="actions">
  <cr-input id="subscriptionUrl" placeholder="$i18n{subscriptionUrl}"
      .value="${this.newUrl}" ?invalid="${this.newUrlInvalid}"
      error-message="$i18n{subscriptionInvalid}"
      @value-changed="${this.onNewUrlValueChanged}">
  </cr-input>
  <cr-button id="subscriptionAdd" ?disabled="${!this.newUrl}"
      @click="${this.onAddSubscriptionClick}">
    $i18n{subscriptionAdd}
  </cr-button>
</div>
<div id="subscriptions" class="card"
    ?hidden="${this.subscriptions.length === 0}">
  ${this.subscriptions.map(item => html`
    <shields-row label="${item.title}" hint="${this.getStatus(item)}">
      <cr-button data-url="${item.url}" @click="${this.onRefreshClick}">
        $i18n{refresh}
      </cr-button>
      <cr-button data-url="${item.url}" @click="${this.onRemoveClick}">
        $i18n{remove}
      </cr-button>
      <cr-toggle aria-label="${item.title}" ?checked="${item.enabled}"
          data-url="${item.url}" @change="${this.onSubscriptionChange}">
      </cr-toggle>
    </shields-row>`)}
</div>

<h2>$i18n{custom}</h2>
<p class="hint">$i18n{customHint}</p>
<cr-textarea id="customFilters" rows="8" autogrow aria-label="$i18n{custom}"
    .value="${this.customFilters}" spellcheck="false"
    @value-changed="${this.onCustomFiltersValueChanged}">
</cr-textarea>
<div class="actions">
  <cr-button id="saveFilters" class="action-button"
      ?disabled="${!this.customFiltersEdited}"
      @click="${this.onSaveFiltersClick}">
    $i18n{save}
  </cr-button>
  <span class="status" role="status">${this.filterStatus}</span>
</div>

<h2>$i18n{scriptlets}</h2>
<div class="card">
  <shields-row label="$i18n{developer}" hint="$i18n{developerHint}">
    <cr-toggle id="developer" aria-label="$i18n{developer}"
        ?checked="${this.isDeveloper()}" @change="${this.onDeveloperChange}">
    </cr-toggle>
  </shields-row>
  ${this.scriptlets.map((item, index) => html`
    <shields-row label="${item.name}">
      <cr-button data-index="${index}" @click="${this.onEditClick}">
        $i18n{scriptletCode}
      </cr-button>
      <cr-button data-index="${index}" @click="${this.onRemoveScriptletClick}">
        $i18n{remove}
      </cr-button>
    </shields-row>`)}
</div>
${this.isDeveloper() ? html`
  <div class="actions">
    <cr-input id="scriptletName" placeholder="$i18n{scriptletName}"
        .value="${this.scriptletName}" ?invalid="${this.scriptletInvalid}"
        error-message="$i18n{scriptletInvalid}"
        @value-changed="${this.onScriptletNameValueChanged}">
    </cr-input>
  </div>
  <cr-textarea id="scriptletCode" rows="6" autogrow spellcheck="false"
      aria-label="$i18n{scriptletCode}" .value="${this.scriptletCode}"
      @value-changed="${this.onScriptletCodeValueChanged}">
  </cr-textarea>
  <div class="actions">
    <cr-button id="saveScriptlet" @click="${this.onSaveScriptletClick}"
        ?disabled="${!this.scriptletName || !this.scriptletCode}">
      $i18n{save}
    </cr-button>
    <span class="status" role="status">${this.scriptletStatus}</span>
  </div>` : nothing}<!--_html_template_end_-->`;
  // clang-format on
}
