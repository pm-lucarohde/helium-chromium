// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef COMPONENTS_HELIUM_SHIELDS_LIST_PREPROCESSOR_H_
#define COMPONENTS_HELIUM_SHIELDS_LIST_PREPROCESSOR_H_

#include <string>
#include <string_view>

namespace helium_shields {

// Evaluates the condition of an "!#if" directive. Unknown names are false.
bool EvaluateListCondition(std::string_view expression);

// Resolves "!#if", "!#else" and "!#endif" in a filter list, which the engine
// itself would treat as comments, applying the rules of every branch.
std::string PreprocessList(std::string_view list);

}  // namespace helium_shields

#endif  // COMPONENTS_HELIUM_SHIELDS_LIST_PREPROCESSOR_H_
