// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_UI_VIEWS_SHIELDS_BUTTON_H_
#define BRAVE_BROWSER_UI_VIEWS_SHIELDS_BUTTON_H_

#include <memory>

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "brave/browser/brave_shields/brave_shields_tab_helper.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "components/prefs/pref_member.h"
#include "ui/base/interaction/element_identifier.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/controls/button/label_button.h"

class BrowserWindowInterface;
class WebUIBubbleManager;

DECLARE_ELEMENT_IDENTIFIER_VALUE(kShieldsButtonElementId);

// Shows in the address bar whether Shields is on and how much it blocked. Opens
// the panel.
class ShieldsButton : public views::LabelButton,
                      public TabStripModelObserver,
                      public brave_shields::BraveShieldsTabHelper::Observer {
  METADATA_HEADER(ShieldsButton, views::LabelButton)

 public:
  explicit ShieldsButton(BrowserWindowInterface* browser);
  ShieldsButton(const ShieldsButton&) = delete;
  ShieldsButton& operator=(const ShieldsButton&) = delete;
  ~ShieldsButton() override;

  // Shows the state of the active tab. Only sites have the button.
  void Update();

  // views::LabelButton:
  void OnThemeChanged() override;

  // TabStripModelObserver:
  void OnTabStripModelChanged(
      TabStripModel* tab_strip_model,
      const TabStripModelChange& change,
      const TabStripSelectionChange& selection) override;

  // brave_shields::BraveShieldsTabHelper::Observer:
  void OnResourcesChanged() override;
  void OnShieldsEnabledChanged() override;
  void OnRepeatedReloadsDetected() override;

 private:
  void ObserveTab(tabs::TabInterface* tab);
  void TogglePanel();

  const raw_ptr<BrowserWindowInterface> browser_;
  std::unique_ptr<WebUIBubbleManager> panel_;
  BooleanPrefMember show_count_;
  // Null if the tab has no page yet or is closed.
  base::WeakPtr<brave_shields::BraveShieldsTabHelper> tab_helper_;
};

#endif  // BRAVE_BROWSER_UI_VIEWS_SHIELDS_BUTTON_H_
