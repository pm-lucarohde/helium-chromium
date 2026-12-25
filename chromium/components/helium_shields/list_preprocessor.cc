// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "components/helium_shields/list_preprocessor.h"

#include <vector>

#include "base/containers/fixed_flat_set.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"

namespace helium_shields {

namespace {

// Names that hold for this engine on desktop. Follows what brave-core's list
// packager assumes, with mobile, lite and Manifest V3 variants turned off.
constexpr auto kTrueNames = base::MakeFixedFlatSet<std::string_view>({
    "adguard_ext_chromium",
    "adguard_ext_opera",
    "cap_user_stylesheet",
    "env_chromium",
    "ext_ublock",
    "true",
});

// Conditions come from remote lists, so nesting has to be bounded.
constexpr int kMaxDepth = 16;

// Finds `op` outside of any parentheses.
size_t FindOperator(std::string_view text, std::string_view op) {
  int depth = 0;
  for (size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '(') {
      ++depth;
    } else if (text[i] == ')') {
      --depth;
    } else if (depth == 0 && text.substr(i).starts_with(op)) {
      return i;
    }
  }
  return std::string_view::npos;
}

bool Evaluate(std::string_view text, int depth) {
  text = base::TrimWhitespaceASCII(text, base::TRIM_ALL);
  if (text.empty() || depth > kMaxDepth) {
    return false;
  }
  if (size_t at = FindOperator(text, "||"); at != std::string_view::npos) {
    return Evaluate(text.substr(0, at), depth + 1) ||
           Evaluate(text.substr(at + 2), depth + 1);
  }
  if (size_t at = FindOperator(text, "&&"); at != std::string_view::npos) {
    return Evaluate(text.substr(0, at), depth + 1) &&
           Evaluate(text.substr(at + 2), depth + 1);
  }
  if (text.front() == '!') {
    return !Evaluate(text.substr(1), depth + 1);
  }
  if (text.front() == '(' && text.back() == ')') {
    return Evaluate(text.substr(1, text.size() - 2), depth + 1);
  }
  return kTrueNames.contains(text);
}

}  // namespace

bool EvaluateListCondition(std::string_view expression) {
  return Evaluate(expression, 0);
}

std::string PreprocessList(std::string_view list) {
  struct Block {
    // Whether the block around this one is active
    bool parent;
    bool condition;
  };
  std::vector<Block> blocks;
  bool active = true;

  std::string output;
  output.reserve(list.size());
  for (std::string_view line : base::SplitStringPiece(
           list, "\n", base::KEEP_WHITESPACE, base::SPLIT_WANT_ALL)) {
    std::string_view trimmed =
        base::TrimWhitespaceASCII(line, base::TRIM_ALL);
    if (trimmed.starts_with("!#if ")) {
      blocks.push_back({active, EvaluateListCondition(trimmed.substr(5))});
      active = active && blocks.back().condition;
    } else if (trimmed == "!#else") {
      if (!blocks.empty()) {
        blocks.back().condition = !blocks.back().condition;
        active = blocks.back().parent && blocks.back().condition;
      }
    } else if (trimmed == "!#endif") {
      if (!blocks.empty()) {
        active = blocks.back().parent;
        blocks.pop_back();
      }
    } else if (active) {
      output.append(line);
      output.push_back('\n');
    }
  }
  return output;
}

}  // namespace helium_shields
