/* Copyright (c) 2022 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "third_party/blink/renderer/core/frame/local_frame.h"

#include "third_party/blink/public/platform/web_content_settings_client.h"

#define ScriptEnabled ScriptEnabled_ChromiumImpl

#include <third_party/blink/renderer/core/frame/local_frame.cc>

#undef ScriptEnabled

namespace blink {

bool LocalFrame::ScriptEnabled(const KURL& script_url) {
  bool enabled = ScriptEnabled_ChromiumImpl();
  auto* client = GetContentSettingsClient();
  if (client) {
    return client->AllowScriptFromSource(enabled, script_url);
  }
  return enabled;
}

}  // namespace blink
