// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "components/helium_shields/list_preprocessor.h"

#include <string>

#include "testing/gtest/include/gtest/gtest.h"

namespace helium_shields {

TEST(ListPreprocessorTest, Conditions) {
  EXPECT_TRUE(EvaluateListCondition("env_chromium"));
  EXPECT_FALSE(EvaluateListCondition("!env_chromium"));
  EXPECT_FALSE(EvaluateListCondition("env_mobile"));
  EXPECT_TRUE(EvaluateListCondition("!env_mobile"));
  EXPECT_FALSE(EvaluateListCondition("some_future_name"));
  EXPECT_FALSE(EvaluateListCondition(""));
  EXPECT_TRUE(EvaluateListCondition(
      "(adguard_ext_chromium || adguard_ext_firefox || adguard_ext_opera)"));
  EXPECT_FALSE(EvaluateListCondition(
      "(!adguard_ext_chromium_mv3 && !ext_ublock)"));
  EXPECT_TRUE(EvaluateListCondition("(env_firefox) || (env_chromium)"));
  EXPECT_FALSE(EvaluateListCondition("env_firefox && env_chromium || false"));

  // Only has to return, no matter how deep the nesting is
  EvaluateListCondition(std::string(100000, '('));
  EvaluateListCondition(std::string(100000, '!'));
}

TEST(ListPreprocessorTest, Branches) {
  EXPECT_EQ("a\nc\nd\n", PreprocessList("a\n!#if env_firefox\nb\n!#else\nc\n"
                                        "!#endif\nd"));
  EXPECT_EQ("a\n", PreprocessList("!#if env_chromium\r\na\n!#else\r\nb\n"
                                  "!#endif\r"));
}

TEST(ListPreprocessorTest, NestedInInactiveBlock) {
  EXPECT_EQ("d\n", PreprocessList("!#if env_mobile\n!#if env_chromium\na\n"
                                  "!#else\nb\n!#endif\nc\n!#endif\nd"));
}

TEST(ListPreprocessorTest, Unbalanced) {
  EXPECT_EQ("a\nb\n", PreprocessList("!#endif\na\n!#else\nb"));
  EXPECT_EQ("a\n", PreprocessList("a\n!#if env_firefox\nb"));
}

TEST(ListPreprocessorTest, KeepsOtherComments) {
  EXPECT_EQ("! Title: x\n!#include y.txt\n||ads.example^\n",
            PreprocessList("! Title: x\n!#include y.txt\n||ads.example^"));
}

}  // namespace helium_shields
