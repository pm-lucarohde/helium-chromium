// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/ui/views/shields_button.h"

#include <string>

#include "base/functional/bind.h"
#include "base/i18n/number_formatting.h"
#include "brave/browser/ui/webui/shields/shields_panel_ui.h"
#include "brave/browser/ui/webui/shields/shields_ui_constants.h"
#include "brave/components/constants/pref_names.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/layout_constants.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/bubble/webui_bubble_manager.h"
#include "chrome/browser/ui/views/location_bar/location_bar_util.h"
#include "components/strings/grit/components_strings.h"
#include "components/vector_icons/vector_icons.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/border.h"
#include "ui/views/controls/button/menu_button_controller.h"
#include "ui/views/controls/highlight_path_generator.h"
#include "ui/views/view_class_properties.h"
#include "url/gurl.h"

namespace {
constexpr int kMaxCount = 99;
constexpr auto kPadding = gfx::Insets::VH(0, 6);
constexpr int kCountSpacing = 4;
}  // namespace

DEFINE_ELEMENT_IDENTIFIER_VALUE(kShieldsButtonElementId);

ShieldsButton::ShieldsButton(BrowserWindowInterface* browser)
    : browser_(browser) {
  SetProperty(views::kElementIdentifierKey, kShieldsButtonElementId);
  SetBorder(views::CreateEmptyBorder(kPadding));
  SetImageLabelSpacing(kCountSpacing);
  // The panel closes if the button is clicked while it is open.
  SetButtonController(std::make_unique<views::MenuButtonController>(
      this,
      base::BindRepeating(&ShieldsButton::TogglePanel, base::Unretained(this)),
      std::make_unique<views::Button::DefaultButtonControllerDelegate>(this)));
  views::InstallRoundRectHighlightPathGenerator(
      this, gfx::Insets(),
      GetLayoutConstant(LayoutConstant::kLocationBarChildCornerRadius));

  show_count_.Init(
      kShieldsStatsBadgeVisible, browser->GetProfile()->GetPrefs(),
      base::BindRepeating(&ShieldsButton::Update, base::Unretained(this)));
  TabStripModel* tab_strip_model = browser->GetTabStripModel();
  tab_strip_model->AddObserver(this);
  ObserveTab(tab_strip_model->GetActiveTab());
  Update();
}

ShieldsButton::~ShieldsButton() {
  ObserveTab(nullptr);
}

void ShieldsButton::Update() {
  const bool is_site =
      tab_helper_ && tab_helper_->GetCurrentSiteURL().SchemeIsHTTPOrHTTPS();
  SetVisible(is_site);
  if (!is_site) {
    return;
  }

  const bool enabled = tab_helper_->IsBraveShieldsEnabled();
  const int count = enabled ? tab_helper_->GetTotalBlockedCount() : 0;
  SetImageModel(
      views::Button::STATE_NORMAL,
      ui::ImageModel::FromVectorIcon(
          enabled ? vector_icons::kShieldCheckIcon
                  : vector_icons::kShieldCrossIcon,
          kColorOmniboxResultsIcon,
          GetLayoutConstant(LayoutConstant::kLocationBarTrailingIconSize)));

  std::u16string text;
  if (count > 0 && show_count_.GetValue()) {
    text = count > kMaxCount ? base::FormatNumber(kMaxCount) + u"+"
                             : base::FormatNumber(count);
  }
  if (GetText() != text) {
    SetText(text);
  }

  const std::u16string tooltip =
      enabled ? l10n_util::GetPluralStringFUTF16(IDS_SHIELDS_BUTTON_TOOLTIP,
                                                 count)
              : l10n_util::GetStringUTF16(IDS_SHIELDS_BUTTON_TOOLTIP_OFF);
  SetTooltipText(tooltip);
  GetViewAccessibility().SetName(tooltip);
}

void ShieldsButton::OnThemeChanged() {
  LabelButton::OnThemeChanged();
  ConfigureInkDropForRefresh2023(this, kColorOmniboxIconHover,
                                 kColorOmniboxIconPressed);
  SetEnabledTextColors(kColorOmniboxResultsIcon);
}

void ShieldsButton::OnTabStripModelChanged(
    TabStripModel* tab_strip_model,
    const TabStripModelChange& change,
    const TabStripSelectionChange& selection) {
  if (selection.active_tab_changed()) {
    ObserveTab(selection.new_tab);
    Update();
  }
}

void ShieldsButton::OnResourcesChanged() {
  Update();
}

void ShieldsButton::OnShieldsEnabledChanged() {
  Update();
}

void ShieldsButton::OnRepeatedReloadsDetected() {
  // The page may be broken, but a bubble that nobody asked for is worse.
}

void ShieldsButton::ObserveTab(tabs::TabInterface* tab) {
  if (tab_helper_) {
    tab_helper_->RemoveObserver(this);
  }
  tab_helper_ = nullptr;
  if (auto* tab_helper = brave_shields::BraveShieldsTabHelper::From(tab)) {
    tab_helper_ = tab_helper->GetWeakPtr();
    tab_helper_->AddObserver(this);
  }
}

void ShieldsButton::TogglePanel() {
  if (panel_ && panel_->GetBubbleWidget()) {
    panel_->CloseBubble();
    return;
  }
  if (!panel_) {
    panel_ = WebUIBubbleManager::Create<ShieldsPanelUI>(
        browser_, GURL(shields_ui::kPanelURL), IDS_SHIELDS_TITLE);
  }
  panel_->ShowBubble(this);
}

BEGIN_METADATA(ShieldsButton)
END_METADATA
