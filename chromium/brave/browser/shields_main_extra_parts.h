// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_SHIELDS_MAIN_EXTRA_PARTS_H_
#define BRAVE_BROWSER_SHIELDS_MAIN_EXTRA_PARTS_H_

#include <memory>

#include "chrome/browser/chrome_browser_main_extra_parts.h"

class BraveBrowserProcessImpl;

// Creates, starts and destroys the services of Shields.
class ShieldsMainExtraParts : public ChromeBrowserMainExtraParts {
 public:
  ShieldsMainExtraParts();
  ShieldsMainExtraParts(const ShieldsMainExtraParts&) = delete;
  ShieldsMainExtraParts& operator=(const ShieldsMainExtraParts&) = delete;
  ~ShieldsMainExtraParts() override;

  // ChromeBrowserMainExtraParts:
  void PreCreateThreads() override;
  void PostProfileInit(Profile* profile, bool is_initial_profile) override;
  void PostDestroyThreads() override;

 private:
  std::unique_ptr<BraveBrowserProcessImpl> browser_process_;
};

#endif  // BRAVE_BROWSER_SHIELDS_MAIN_EXTRA_PARTS_H_
