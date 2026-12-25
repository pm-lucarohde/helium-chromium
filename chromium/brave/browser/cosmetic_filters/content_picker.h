// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_COSMETIC_FILTERS_CONTENT_PICKER_H_
#define BRAVE_BROWSER_COSMETIC_FILTERS_CONTENT_PICKER_H_

class BrowserWindowInterface;

namespace brave {

// Whether elements on the page in the active tab can be blocked.
bool CanLaunchContentPicker(BrowserWindowInterface* browser);

// Lets the user pick an element to block, if the active tab allows it.
void LaunchContentPicker(BrowserWindowInterface* browser);

}  // namespace brave

#endif  // BRAVE_BROWSER_COSMETIC_FILTERS_CONTENT_PICKER_H_
