// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_CONTENT_PUBLIC_BROWSER_DEVTOOLS_ADBLOCK_DEVTOOLS_INSTUMENTATION_H_
#define BRAVE_CONTENT_PUBLIC_BROWSER_DEVTOOLS_ADBLOCK_DEVTOOLS_INSTUMENTATION_H_

#include <cstdint>
#include <optional>
#include <string>

#include "content/public/browser/global_routing_id.h"
#include "third_party/blink/public/mojom/loader/resource_load_info.mojom.h"
#include "url/gurl.h"

namespace content {
class NavigationHandle;
}

// Brave shows in DevTools which filter matched a request. That needs patches to
// the DevTools protocol and frontend, so Helium leaves it out: these are the
// types that the vendored code fills in, and functions that ignore them.
namespace content::devtools_instrumentation {

struct AdblockFilterRuleInfo {
  std::string raw_line;
  uint32_t source_index = 0;
  uint32_t line_number = 0;
  std::string source_title;
};

struct AdblockInfo {
  GURL request_url;
  GURL checked_url;
  std::string source_host;
  std::optional<blink::mojom::ResourceType> resource_type;
  bool aggressive = false;
  bool blocked = false;
  bool did_match_important_rule = false;
  bool did_match_rule = false;
  bool did_match_exception = false;
  bool has_mock_data = false;
  std::optional<std::string> rewritten_url;
  std::optional<AdblockFilterRuleInfo> filter;
  std::optional<AdblockFilterRuleInfo> exception;
};

inline void SendAdblockInfo(content::GlobalRenderFrameHostToken,
                            const std::string& request_id,
                            const AdblockInfo&) {}
inline void SendAdblockInfo(content::NavigationHandle*, const AdblockInfo&) {}

}  // namespace content::devtools_instrumentation

#endif  // BRAVE_CONTENT_PUBLIC_BROWSER_DEVTOOLS_ADBLOCK_DEVTOOLS_INSTUMENTATION_H_
