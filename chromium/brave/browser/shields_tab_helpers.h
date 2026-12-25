// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_SHIELDS_TAB_HELPERS_H_
#define BRAVE_BROWSER_SHIELDS_TAB_HELPERS_H_

namespace content {
class WebContents;
}  // namespace content

// Attaches everything that Shields needs to the contents of a tab.
void AttachShieldsTabHelpers(content::WebContents* web_contents);

#endif  // BRAVE_BROWSER_SHIELDS_TAB_HELPERS_H_
