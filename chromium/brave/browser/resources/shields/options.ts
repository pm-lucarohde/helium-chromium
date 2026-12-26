// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

import {loadTimeData} from 'chrome://resources/js/load_time_data.js';

import {AdBlockMode, CookieMode, HttpsMode} from './shields_ui.mojom-webui.js';

export type OptionKind = 'trackers'|'https'|'cookies';

// The values with the names of their strings, in the settings and in the panel.
// The panel has no labels next to its menus.
const OPTIONS: Record<OptionKind, Array<[number, string, string]>> = {
  trackers: [
    [AdBlockMode.kAggressive, 'trackersAggressive', 'panelTrackersAggressive'],
    [AdBlockMode.kStandard, 'trackersStandard', 'panelTrackersStandard'],
    [AdBlockMode.kAllow, 'trackersAllow', 'panelTrackersAllow'],
  ],
  https: [
    [HttpsMode.kStrict, 'httpsStrict', 'panelHttpsStrict'],
    [HttpsMode.kStandard, 'httpsStandard', 'panelHttpsStandard'],
    [HttpsMode.kDisabled, 'httpsDisabled', 'panelHttpsDisabled'],
  ],
  cookies: [
    [CookieMode.kBlockAll, 'cookiesAll', 'panelCookiesAll'],
    [CookieMode.kBlockCrossSite, 'cookiesCrossSite', 'panelCookiesCrossSite'],
    [CookieMode.kAllow, 'cookiesAllow', 'panelCookiesAllow'],
  ],
};

export function getOptions(
    kind: OptionKind, panel: boolean): Array<{value: number, text: string}> {
  return OPTIONS[kind].map(
      ([value, name, panelName]) =>
          ({value, text: loadTimeData.getString(panel ? panelName : name)}));
}
