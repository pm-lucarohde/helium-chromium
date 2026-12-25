// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import type {Defaults} from './shields_ui.mojom-webui.js';
import {AdBlockMode, CookieMode, HttpsMode, PageCallbackRouter, PageHandlerFactory, PageHandlerRemote} from './shields_ui.mojom-webui.js';

// Until the browser has answered.
export const NO_DEFAULTS: Defaults = {
  adBlockMode: AdBlockMode.kStandard,
  httpsMode: HttpsMode.kStandard,
  cookieMode: CookieMode.kBlockCrossSite,
  toggles: [],
};

// The connection to the browser, shared by the elements of the settings page.
export class BrowserProxy {
  handler: PageHandlerRemote = new PageHandlerRemote();
  page: PageCallbackRouter = new PageCallbackRouter();

  constructor() {
    PageHandlerFactory.getRemote().createPageHandler(
        this.page.$.bindNewPipeAndPassRemote(),
        this.handler.$.bindNewPipeAndPassReceiver());
  }

  static getInstance(): BrowserProxy {
    return instance || (instance = new BrowserProxy());
  }
}

let instance: BrowserProxy|null = null;
