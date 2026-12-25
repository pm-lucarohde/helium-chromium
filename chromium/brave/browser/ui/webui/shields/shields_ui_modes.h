// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_UI_MODES_H_
#define BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_UI_MODES_H_

#include "brave/browser/ui/webui/shields/shields_ui.mojom.h"
#include "brave/components/brave_shields/core/common/shields_settings.mojom.h"

namespace shields_ui {

// The enums have the same order, so a cast converts between them.
#define SHIELDS_UI_SAME(Ui, ui_value, Core, core_value)      \
  static_assert(static_cast<int>(mojom::Ui::ui_value) ==     \
                static_cast<int>(brave_shields::mojom::Core::core_value))
SHIELDS_UI_SAME(AdBlockMode, kAggressive, AdBlockMode, AGGRESSIVE);
SHIELDS_UI_SAME(AdBlockMode, kStandard, AdBlockMode, STANDARD);
SHIELDS_UI_SAME(AdBlockMode, kAllow, AdBlockMode, ALLOW);
SHIELDS_UI_SAME(HttpsMode, kStrict, HttpsUpgradeMode, STRICT_MODE);
SHIELDS_UI_SAME(HttpsMode, kStandard, HttpsUpgradeMode, STANDARD_MODE);
SHIELDS_UI_SAME(HttpsMode, kDisabled, HttpsUpgradeMode, DISABLED_MODE);
SHIELDS_UI_SAME(CookieMode, kBlockCrossSite, CookieBlockMode,
                CROSS_SITE_BLOCKED);
SHIELDS_UI_SAME(CookieMode, kBlockAll, CookieBlockMode, BLOCKED);
SHIELDS_UI_SAME(CookieMode, kAllow, CookieBlockMode, ALLOW);
#undef SHIELDS_UI_SAME

}  // namespace shields_ui

#endif  // BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_UI_MODES_H_
