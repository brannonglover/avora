// Copyright 2026 Avora. All rights reserved.

#include "chrome/browser/ui/views/avora/avora_import_dialog_view.h"
#include "chrome/browser/avora/avora_import_provenance.h"
#include "chrome/browser/avora/avora_pinned_folders.h"
#include "chrome/browser/avora/avora_pinned_items.h"
#include "chrome/browser/avora/import/arc_sidebar_parser.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <string_view>
#include <utility>

#include "base/functional/bind.h"
#include "build/build_config.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "cc/paint/paint_flags.h"
#include "chrome/browser/avora/avora_imported_link_store.h"
#include "chrome/browser/avora/avora_space_manager.h"
#include "chrome/browser/avora/avora_window_space.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/base_window.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/combobox_model.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/point_f.h"
#include "ui/shell_dialogs/select_file_policy.h"
#include "ui/shell_dialogs/selected_file_info.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/border.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/scroll_view.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/box_layout_view.h"
#include "ui/views/view_utils.h"
#include "ui/views/bubble/bubble_frame_view.h"
#include "ui/views/window/non_client_view.h"

#if BUILDFLAG(IS_MAC)
#include "chrome/browser/ui/views/avora/avora_caption_buttons_mac.h"
#endif
#include "ui/views/widget/widget.h"

namespace avora {

namespace {

constexpr int kDialogWidth = 400;
// Space between the dialog title and the first row of content.
constexpr int kDialogTopInset = 22;
// The card surface shared with the first-run offer, so the frame, the header
// and the buttons all sit on one colour.
constexpr SkColor kCardBg = SkColorSetRGB(0x1E, 0x22, 0x2A);
constexpr int kRowHeight = 36;
constexpr int kRowHPadding = 16;
constexpr int kRowVPadding = 6;
constexpr int kSectionSpacing = 12;
// Tallest the profile list grows before it scrolls, so the destination and
// the buttons stay on screen however many profiles were found.
constexpr int kListMaxHeight = 360;
// The radio mark at the start of each profile row.
constexpr int kRadioDiameter = 14;
constexpr int kRadioDotDiameter = 6;
constexpr int kRadioGap = 10;
constexpr SkColor kAccent = SkColorSetRGB(0x6E, 0xA1, 0xF7);
constexpr SkColor kTextColor = SkColorSetRGB(0xED, 0xF2, 0xF5);
constexpr SkColor kSelectedBg = SkColorSetARGB(0x24, 0x6E, 0xA1, 0xF7);
constexpr SkColor kHoverBg = SkColorSetARGB(0x10, 0xFF, 0xFF, 0xFF);
constexpr SkColor kRadioRing = SkColorSetARGB(0x66, 0xED, 0xF2, 0xF5);

// One choice in the profile list: a radio mark, the profile name and what it
// holds.  Only one row is ever selected, and the radio mark says so, so the
// list reads as "pick one" rather than as a summary of everything found.
class ProfileRow : public views::Button {
  METADATA_HEADER(ProfileRow, views::Button)

 public:
  ProfileRow(const std::u16string& name,
             const std::u16string& detail,
             bool selected,
             PressedCallback callback)
      : views::Button(std::move(callback)), selected_(selected) {
    auto* layout = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal,
        gfx::Insets::TLBR(kRowVPadding,
                          kRowHPadding + kRadioDiameter + kRadioGap,
                          kRowVPadding, kRowHPadding),
        8));
    layout->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);

    auto* name_label = AddChildView(std::make_unique<views::Label>(name));
    name_label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    name_label->SetEnabledColor(kTextColor);
    name_label->SetElideBehavior(gfx::ELIDE_TAIL);
    layout->SetFlexForView(name_label, 1);

    auto* detail_label =
        AddChildView(std::make_unique<views::Label>(detail));
    detail_label->SetHorizontalAlignment(gfx::ALIGN_RIGHT);
    detail_label->SetEnabledColor(SkColorSetARGB(0x99, 0xED, 0xF2, 0xF5));

    SetPreferredSize(gfx::Size(kDialogWidth, kRowHeight));
    GetViewAccessibility().SetRole(ax::mojom::Role::kRadioButton);
    GetViewAccessibility().SetName(name + u", " + detail);
    UpdateCheckedState();
  }

  void SetSelected(bool selected) {
    if (selected_ == selected) return;
    selected_ = selected;
    UpdateCheckedState();
    SchedulePaint();
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    if (selected_) {
      canvas->FillRect(GetLocalBounds(), kSelectedBg);
    } else if (GetState() == STATE_HOVERED || GetState() == STATE_PRESSED) {
      canvas->FillRect(GetLocalBounds(), kHoverBg);
    }

    const gfx::PointF center(kRowHPadding + kRadioDiameter / 2.0f,
                             height() / 2.0f);
    cc::PaintFlags ring;
    ring.setAntiAlias(true);
    ring.setStyle(cc::PaintFlags::kStroke_Style);
    ring.setStrokeWidth(1.5f);
    ring.setColor(selected_ ? kAccent : kRadioRing);
    canvas->DrawCircle(center, kRadioDiameter / 2.0f - 0.75f, ring);
    if (selected_) {
      cc::PaintFlags dot;
      dot.setAntiAlias(true);
      dot.setStyle(cc::PaintFlags::kFill_Style);
      dot.setColor(kAccent);
      canvas->DrawCircle(center, kRadioDotDiameter / 2.0f, dot);
    }
  }

 private:
  void UpdateCheckedState() {
    GetViewAccessibility().SetCheckedState(
        selected_ ? ax::mojom::CheckedState::kTrue
                  : ax::mojom::CheckedState::kFalse);
  }

  bool selected_ = false;
};

// A secondary line of dialog text: left-aligned, wrapping, dimmed by `alpha`.
std::unique_ptr<views::Label> MakeNote(const std::u16string& text,
                                       SkAlpha alpha,
                                       const gfx::Insets& insets) {
  auto label = std::make_unique<views::Label>(text);
  label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  label->SetEnabledColor(SkColorSetA(kTextColor, alpha));
  label->SetMultiLine(true);
  label->SetMaximumWidth(kDialogWidth - insets.width());
  label->SetBorder(views::CreateEmptyBorder(insets));
  return label;
}

std::u16string Plural(int count,
                      std::u16string_view one,
                      std::u16string_view many) {
  return base::NumberToString16(count) + u" " +
         std::u16string(count == 1 ? one : many);
}

BEGIN_METADATA(ProfileRow)
END_METADATA

class SpaceComboboxModel : public ui::ComboboxModel {
 public:
  explicit SpaceComboboxModel(std::vector<std::u16string> names)
      : names_(std::move(names)) {}

  size_t GetItemCount() const override { return names_.size(); }
  std::u16string GetItemAt(size_t index) const override {
    return index < names_.size() ? names_[index] : std::u16string();
  }

 private:
  std::vector<std::u16string> names_;
};

}  // namespace

// static
namespace {
// Synthetic browser id for Arc's Spaces/pinned-tabs import.  Distinct from
// "arc", which is Arc's (largely vestigial) Chromium bookmark store.
constexpr char kArcSpacesBrowserId[] = "arc_spaces";
}  // namespace

std::u16string AvoraImportDialogView::BrowserDisplayName(
    const std::string& browser) {
  if (browser == "chrome") return u"Chrome";
  if (browser == "edge") return u"Microsoft Edge";
  if (browser == "firefox") return u"Firefox";
  if (browser == "safari") return u"Safari";
  if (browser == "arc") return u"Arc";
  if (browser == kArcSpacesBrowserId) return u"Arc";
  return base::UTF8ToUTF16(browser);
}

// static
void AvoraImportDialogView::Show(BrowserWindowInterface* browser,
                                 WindowSpaceState* window_space_state,
                                 RevealCallback on_reveal,
                                 const std::string& pre_select_source_id,
                                 const std::string& pre_select_browser) {
  auto delegate = std::make_unique<views::DialogDelegate>();
  views::DialogDelegate* delegate_ptr = delegate.get();
  auto* contents =
      delegate_ptr->SetContentsView(std::make_unique<AvoraImportDialogView>(
          std::move(delegate), browser, window_space_state,
          std::move(on_reveal), pre_select_source_id, pre_select_browser));
  views::Widget* widget = views::DialogDelegate::CreateDialogWidget(
      delegate_ptr, browser->GetWindow()->GetNativeWindow(),
      gfx::NativeView());
  // Avora: paint the frame in the card colour so no strip of Chromium grey
  // shows between the header, the contents and the buttons.
  if (auto* frame = views::AsViewClass<views::BubbleFrameView>(
          widget->non_client_view()->frame_view())) {
    frame->SetBackgroundColor(kCardBg);
  }
#if BUILDFLAG(IS_MAC)
  // The window-modal NSWindow carries a native title bar; without this it
  // paints a lighter strip across the header.
  SetTitlebarTransparent(widget->GetNativeWindow());
#endif
  widget->Show();
  contents->ScrollSelectionIntoView();
}

AvoraImportDialogView::AvoraImportDialogView(
    std::unique_ptr<views::DialogDelegate> delegate,
    BrowserWindowInterface* browser,
    WindowSpaceState* window_space_state,
    RevealCallback on_reveal,
    const std::string& pre_select_source_id,
    const std::string& pre_select_browser)
    : delegate_(std::move(delegate)),
      browser_(browser),
      window_space_state_(window_space_state),
      on_reveal_(std::move(on_reveal)),
      pre_select_source_id_(pre_select_source_id),
      pre_select_browser_(pre_select_browser) {
  // The title stays set for the window and for screen readers, but neither
  // macOS nor the frame draws it: a shown title puts a native title bar
  // across the top of the window, over the frame's own copy of the title.
  // AddHeader() draws Avora's header instead, as the first-run offer does.
  delegate_->SetTitle(u"Import from Another Browser");
  delegate_->SetShowTitle(false);
  delegate_->SetShowCloseButton(false);
  // With no title the frame still reserves its title margin above the
  // contents; zeroing it hands the top of the window to AddHeader().
  delegate_->set_title_margins(gfx::Insets());
  delegate_->SetModalType(ui::mojom::ModalType::kWindow);
  delegate_->SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));

  // `delegate_` is owned by this view, so it can never outlive `this`.
  // The bool return keeps the dialog open for the states that advance
  // in place instead of closing.
  delegate_->SetAcceptCallbackWithClose(base::BindRepeating(
      &AvoraImportDialogView::OnAccept, base::Unretained(this)));

  SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical));

  // Avora: breathing room under the dialog title, which otherwise sits hard
  // against the first label.
  SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(kDialogTopInset, 0, 0, 0)));

  // Detect all supported browsers.
  browsers_ = AvoraImportCoordinator::DetectAllBrowsers();

  // Avora: Arc's Spaces and pinned tabs are offered here alongside the
  // bookmark sources, so one dialog covers every browser.  It is presented as
  // a synthetic DetectedBrowser so it reuses the same selection UI, but it is
  // a different kind of import: it creates Avora Spaces and pinned items
  // rather than an ImportedSource, and so ignores the destination-Space
  // picker below.  See OnImportClicked().
  if (auto arc = ArcSidebarParser::ParseSidebarFile(
          ArcSidebarParser::DefaultSidebarPath())) {
    if (!arc->spaces.empty()) {
      DetectedBrowser arc_browser;
      arc_browser.browser = kArcSpacesBrowserId;
      DetectedProfile all_spaces;
      all_spaces.directory_name = "all";
      all_spaces.display_name = "Spaces and pinned tabs";
      all_spaces.bookmark_count = arc->stats.tabs_imported;
      arc_browser.profiles.push_back(std::move(all_spaces));
      arc_spaces_count_ = arc->stats.spaces_imported;
      // Listed straight after Arc's bookmarks so both sit under one "Arc"
      // heading; see BuildSelectionUI().
      auto arc_bookmarks = std::find_if(
          browsers_.begin(), browsers_.end(),
          [](const DetectedBrowser& b) { return b.browser == "arc"; });
      browsers_.insert(arc_bookmarks == browsers_.end()
                           ? browsers_.end()
                           : std::next(arc_bookmarks),
                       std::move(arc_browser));
    }
  }

  // Load available Spaces.
  Profile* profile = browser_->GetProfile();
  SpaceManager space_manager(profile->GetPrefs());
  spaces_ = space_manager.GetSpaces();

  // Check if any importable profiles exist across all browsers.
  bool any_importable = false;
  bool any_permission_denied = false;
  for (const auto& b : browsers_) {
    for (const auto& p : b.profiles) {
      if (p.bookmark_count > 0) {
        any_importable = true;
      }
      if (p.access_status == ProfileAccessStatus::kPermissionDenied) {
        any_permission_denied = true;
      }
    }
  }

  if (browsers_.empty()) {
    BuildErrorUI(u"No supported browsers were detected on this computer.");
    return;
  }

  if (!any_importable && !any_permission_denied) {
    BuildErrorUI(
        u"Supported browsers were found, but no profiles contain bookmarks.");
    return;
  }

  if (!any_importable && any_permission_denied) {
    // Safari-only: no directly importable profiles, but we detected Safari
    // data behind TCC.  Show the export fallback UI rather than a dead end.
    if (spaces_.empty()) {
      BuildErrorUI(u"No Avora Spaces are available. Create a Space first.");
      return;
    }
    BuildSafariExportFallbackUI();
    return;
  }

  if (spaces_.empty()) {
    BuildErrorUI(u"No Avora Spaces are available. Create a Space first.");
    return;
  }

  BuildSelectionUI();
}

AvoraImportDialogView::~AvoraImportDialogView() = default;

void AvoraImportDialogView::AddHeader() {
  auto* title = AddChildView(std::make_unique<views::Label>(
      u"Import from Another Browser",
      views::Label::CustomFont{gfx::FontList({std::string("system-ui")},
                                             gfx::Font::NORMAL, 17,
                                             gfx::Font::Weight::SEMIBOLD)}));
  title->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  title->SetEnabledColor(kTextColor);
  title->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(0, kRowHPadding, 10, kRowHPadding)));
}

void AvoraImportDialogView::ResizeToPreferredSize() {
  InvalidateLayout();
  if (views::Widget* widget = GetWidget()) {
    // The whole window's size -- title and buttons included -- not just this
    // contents view's, which would leave the window too short.
    widget->SetSize(widget->non_client_view()->GetPreferredSize());
  }
}

void AvoraImportDialogView::ScrollSelectionIntoView() {
  views::Widget* widget = GetWidget();
  if (!widget) return;
  widget->LayoutRootViewIfNecessary();
  for (auto& entry : profile_rows_) {
    if (entry.selection == selected_) {
      entry.view->ScrollViewToVisible();
      return;
    }
  }
}

bool AvoraImportDialogView::OnAccept() {
  if (state_ == State::kSelection) {
    OnImportClicked();
    return false;
  }
  if (state_ == State::kMissingSource) {
    // Transition to the generic selection UI.
    pre_select_source_id_.clear();
    BuildSelectionUI();
    ResizeToPreferredSize();
    return false;
  }
  if (state_ == State::kSafariExport) {
    OpenSafariExportPicker();
    return false;
  }
  // kResult or kError — closing the dialog.
  if (state_ == State::kResult && !post_import_source_id_.empty() &&
      on_reveal_) {
    std::move(on_reveal_).Run(post_import_source_id_);
  }
  return true;
}

void AvoraImportDialogView::OpenSafariExportPicker() {
  // Open a file picker for the exported .html file.
  ui::SelectFileDialog::FileTypeInfo file_types;
  file_types.extensions.push_back({FILE_PATH_LITERAL("html"),
                                   FILE_PATH_LITERAL("htm")});
  file_types.extension_description_overrides.push_back(
      u"HTML Bookmark Files");
  file_types.include_all_files = true;

  select_file_dialog_ = ui::SelectFileDialog::Create(this, nullptr);
  select_file_dialog_->SelectFile(
      ui::SelectFileDialog::SELECT_OPEN_FILE,
      u"Select exported bookmark file", base::FilePath(), &file_types, 0,
      std::string(), GetWidget()->GetNativeWindow(), nullptr);
}

void AvoraImportDialogView::BuildSelectionUI() {
  RemoveAllChildViews();
  AddHeader();
  profile_rows_.clear();
  space_combobox_ = nullptr;
  space_picker_ = nullptr;
  arc_spaces_note_ = nullptr;

  // What to do, said plainly: one profile per import.  Without this the list
  // of every browser and profile read as a summary of what was about to be
  // imported, all at once.
  auto* heading = AddChildView(std::make_unique<views::Label>(
      u"Choose one profile to import"));
  heading->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  heading->SetEnabledColor(kTextColor);
  heading->SetFontList(
      heading->font_list().DeriveWithWeight(gfx::Font::Weight::SEMIBOLD));
  heading->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(4, kRowHPadding, 4, kRowHPadding)));

  AddChildView(MakeNote(
      u"Each import appears on its own in Imported. You can come back for "
      u"the others any time.",
      0x99, gfx::Insets::TLBR(0, kRowHPadding, 10, kRowHPadding)));

  // Pre-select: if pre_select_source_id_ is set, find the matching
  // browser/profile/Space by computing source IDs for all detected profiles.
  bool found_default = false;
  size_t pre_select_space_index = 0;
  bool pre_select_requested = !pre_select_source_id_.empty();

  if (pre_select_requested) {
    // Look up the persisted source to find its space_id and display info.
    Profile* ps_profile = browser_->GetProfile();
    ImportedLinkStore ps_store(ps_profile->GetPrefs());
    const ImportedSource* existing =
        ps_store.GetSourceById(pre_select_source_id_);
    std::string target_space_id =
        existing ? existing->space_id : std::string();

    // Find the matching Space index.
    for (size_t si = 0; si < spaces_.size(); si++) {
      if (spaces_[si].id == target_space_id) {
        pre_select_space_index = si;
        break;
      }
    }

    // Match by recomputing source IDs against all detected profiles.
    for (size_t bi = 0; bi < browsers_.size() && !found_default; bi++) {
      for (size_t pi = 0; pi < browsers_[bi].profiles.size(); pi++) {
        const auto& p = browsers_[bi].profiles[pi];
        if (p.bookmark_count <= 0) continue;
        std::string computed_id =
            AvoraImportCoordinator::GenerateImportedSourceId(
                browsers_[bi].browser, p.directory_name, target_space_id);
        if (computed_id == pre_select_source_id_) {
          selected_ = {bi, pi};
          found_default = true;
          break;
        }
      }
    }

    // If the pre-selected source could not be found, show the
    // missing-source UI instead of silently selecting another profile.
    if (!found_default && existing) {
      BuildMissingSourceUI(existing->browser, existing->profile_name);
      return;
    }
    if (!found_default && !existing) {
      // Source itself was deleted from the store — stale context menu.
      BuildMissingSourceUI(std::string(), std::string());
      return;
    }
  }

  // Browser picked in the first-run offer: select its largest profile, the
  // likeliest one to be the user's main one.
  if (!found_default && !pre_select_browser_.empty()) {
    int best_count = 0;
    for (size_t bi = 0; bi < browsers_.size(); bi++) {
      if (browsers_[bi].browser != pre_select_browser_) continue;
      for (size_t pi = 0; pi < browsers_[bi].profiles.size(); pi++) {
        if (browsers_[bi].profiles[pi].bookmark_count > best_count) {
          best_count = browsers_[bi].profiles[pi].bookmark_count;
          selected_ = {bi, pi};
          found_default = true;
        }
      }
    }
  }

  // Generic open: select the first importable profile.
  for (size_t bi = 0; bi < browsers_.size() && !found_default; bi++) {
    for (size_t pi = 0; pi < browsers_[bi].profiles.size(); pi++) {
      if (browsers_[bi].profiles[pi].bookmark_count > 0) {
        selected_ = {bi, pi};
        found_default = true;
        break;
      }
    }
  }

  // The profile list scrolls once it outgrows kListMaxHeight, so a machine
  // with many profiles still shows the destination and the buttons.
  auto* scroll = AddChildView(std::make_unique<views::ScrollView>());
  scroll->SetBackgroundColor(std::nullopt);
  scroll->SetHorizontalScrollBarMode(
      views::ScrollView::ScrollBarMode::kDisabled);
  scroll->ClipHeightTo(0, kListMaxHeight);
  auto* list = scroll->SetContents(std::make_unique<views::View>());
  list->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical));

  auto add_row = [&](const std::u16string& name, const std::u16string& detail,
                     ProfileSelection sel) {
    auto* row = list->AddChildView(std::make_unique<ProfileRow>(
        name, detail, sel == selected_,
        base::BindRepeating(&AvoraImportDialogView::OnProfileSelected,
                            base::Unretained(this), sel)));
    profile_rows_.push_back({row, sel});
  };

  // Build browser groups with profile rows.
  std::string last_heading_browser;
  bool first_group = true;
  for (size_t bi = 0; bi < browsers_.size(); bi++) {
    const auto& browser = browsers_[bi];

    // Check if this browser has importable or permission-denied profiles.
    bool has_importable = false;
    std::optional<size_t> permission_denied_index;
    for (size_t pi = 0; pi < browser.profiles.size(); pi++) {
      const auto& p = browser.profiles[pi];
      if (p.bookmark_count > 0) {
        has_importable = true;
      }
      if (p.access_status == ProfileAccessStatus::kPermissionDenied &&
          !permission_denied_index) {
        permission_denied_index = pi;
      }
    }
    if (!has_importable && !permission_denied_index) continue;

    // Browser heading.  Arc's Spaces sit under the same "Arc" heading as
    // Arc's bookmarks when both were found.
    const bool is_arc_spaces = (browser.browser == kArcSpacesBrowserId);
    const bool shares_heading = is_arc_spaces && last_heading_browser == "arc";
    if (!shares_heading) {
      auto* browser_label = list->AddChildView(std::make_unique<views::Label>(
          BrowserDisplayName(browser.browser)));
      browser_label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      browser_label->SetEnabledColor(SkColorSetARGB(0x99, 0xED, 0xF2, 0xF5));
      browser_label->SetBorder(views::CreateEmptyBorder(
          gfx::Insets::TLBR(first_group ? 2 : kSectionSpacing, kRowHPadding,
                            2, kRowHPadding)));
      first_group = false;
    }
    last_heading_browser = browser.browser;

    // Safari's own data is blocked by macOS: say how to export it, and offer
    // the exported file as a row of its own so the instructions lead
    // somewhere.
    if (permission_denied_index && !has_importable) {
      list->AddChildView(MakeNote(
          u"Avora can’t read Safari directly. In Safari, choose "
          u"File → Export → Bookmarks, then pick the saved file "
          u"here.",
          0xB0,
          gfx::Insets::TLBR(2, kRowHPadding + kRadioDiameter + kRadioGap, 4,
                            kRowHPadding)));
      add_row(u"Exported bookmarks file", u"Choose file…",
              {bi, *permission_denied_index, /*safari_export=*/true});
      continue;
    }

    for (size_t pi = 0; pi < browser.profiles.size(); pi++) {
      const auto& prof = browser.profiles[pi];
      if (prof.bookmark_count <= 0) continue;

      // Arc's Spaces row counts Spaces and pinned tabs; every other row
      // counts bookmarks.
      std::u16string detail =
          is_arc_spaces
              ? Plural(arc_spaces_count_, u"Space", u"Spaces") + u" · " +
                    Plural(prof.bookmark_count, u"tab", u"tabs")
              : Plural(prof.bookmark_count, u"bookmark", u"bookmarks");
      add_row(base::UTF8ToUTF16(prof.display_name), detail, {bi, pi});
    }
  }

  // Spacer.
  auto* spacer = AddChildView(std::make_unique<views::View>());
  spacer->SetPreferredSize(gfx::Size(kDialogWidth, kSectionSpacing));

  // ── Destination ──────────────────────────────────────────────────────────
  space_picker_ = AddChildView(std::make_unique<views::View>());
  space_picker_->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical));

  auto* dest_label = space_picker_->AddChildView(
      std::make_unique<views::Label>(u"Add to Space"));
  dest_label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  dest_label->SetEnabledColor(SkColorSetARGB(0xCC, 0xED, 0xF2, 0xF5));
  dest_label->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(0, kRowHPadding, 4, kRowHPadding)));

  // Space combobox.
  std::vector<std::u16string> space_names;
  size_t default_index = 0;

  if (!pre_select_source_id_.empty()) {
    // Pre-selected from "Update Import" — use the source's Space.
    default_index = pre_select_space_index;
  } else {
    // Default to the originating window's active Space.
    const std::string active_space_id =
        window_space_state_ ? window_space_state_->active_space_id()
                            : std::string();
    for (size_t i = 0; i < spaces_.size(); i++) {
      if (spaces_[i].id == active_space_id) {
        default_index = i;
        break;
      }
    }
  }

  for (size_t i = 0; i < spaces_.size(); i++) {
    space_names.push_back(base::UTF8ToUTF16(spaces_[i].name));
  }

  auto combobox_model = std::make_unique<SpaceComboboxModel>(
      std::move(space_names));

  auto* combobox_container = space_picker_->AddChildView(
      std::make_unique<views::BoxLayoutView>());
  combobox_container->SetOrientation(
      views::BoxLayout::Orientation::kHorizontal);
  combobox_container->SetInsideBorderInsets(
      gfx::Insets::VH(0, kRowHPadding));

  auto combobox = std::make_unique<views::Combobox>(
      std::move(combobox_model));
  combobox->SetSelectedIndex(default_index);
  combobox->SetAccessibleName(u"Add to Space");
  combobox->SetCallback(base::BindRepeating(
      &AvoraImportDialogView::UpdateImportButtonLabel,
      base::Unretained(this)));
  space_combobox_ = combobox_container->AddChildView(std::move(combobox));

  // Shown instead of the Space picker for Arc's Spaces, which make Spaces of
  // their own rather than landing in an existing one.
  arc_spaces_note_ = AddChildView(MakeNote(
      u"Each Arc Space becomes an Avora Space, with its pinned tabs and "
      u"folders.",
      0xCC, gfx::Insets::VH(0, kRowHPadding)));

  // Bottom padding.
  auto* bottom_spacer = AddChildView(std::make_unique<views::View>());
  bottom_spacer->SetPreferredSize(gfx::Size(kDialogWidth, 8));

  delegate_->SetButtons(
      static_cast<int>(ui::mojom::DialogButton::kOk) |
      static_cast<int>(ui::mojom::DialogButton::kCancel));
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kCancel, u"Cancel");

  state_ = State::kSelection;
  UpdateDestinationForSelection();
}

void AvoraImportDialogView::BuildErrorUI(const std::u16string& message) {
  state_ = State::kError;
  RemoveAllChildViews();
  AddHeader();
  profile_rows_.clear();
  space_combobox_ = nullptr;
  space_picker_ = nullptr;
  arc_spaces_note_ = nullptr;

  auto* label = AddChildView(std::make_unique<views::Label>(message));
  label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  label->SetEnabledColor(SkColorSetARGB(0xCC, 0xED, 0xF2, 0xF5));
  label->SetMultiLine(true);
  label->SetMaximumWidth(kDialogWidth - 2 * kRowHPadding);
  label->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::VH(kRowHPadding, kRowHPadding)));

  delegate_->SetButtons(static_cast<int>(ui::mojom::DialogButton::kOk));
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kOk, u"Close");
  delegate_->DialogModelChanged();
}

void AvoraImportDialogView::BuildResultUI(
    const ImportResult& result,
    const std::string& browser_name,
    const std::string& profile_name,
    const std::string& space_name) {
  state_ = State::kResult;
  RemoveAllChildViews();
  AddHeader();
  profile_rows_.clear();
  space_combobox_ = nullptr;
  space_picker_ = nullptr;
  arc_spaces_note_ = nullptr;

  std::u16string browser_display =
      BrowserDisplayName(browser_name);

  // Checkmark + count.
  std::u16string msg = u"\u2713 " +
      base::UTF8ToUTF16(
          base::NumberToString(result.stats.links_imported)) +
      u" bookmarks imported from " + browser_display +
      u" \u2014 " +
      base::UTF8ToUTF16(profile_name) +
      u" into " +
      base::UTF8ToUTF16(space_name) + u".";

  auto* label = AddChildView(std::make_unique<views::Label>(msg));
  label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  label->SetEnabledColor(SkColorSetRGB(0xED, 0xF2, 0xF5));
  label->SetMultiLine(true);
  label->SetMaximumWidth(kDialogWidth - 2 * kRowHPadding);
  label->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::VH(kRowHPadding, kRowHPadding)));

  // Contextual help.
  auto* hint = AddChildView(std::make_unique<views::Label>(
      u"They\u2019re ready in Imported. Drag the ones you use most "
      u"to Favorites."));
  hint->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  hint->SetEnabledColor(SkColorSetARGB(0x99, 0xED, 0xF2, 0xF5));
  hint->SetMultiLine(true);
  hint->SetMaximumWidth(kDialogWidth - 2 * kRowHPadding);
  hint->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(0, kRowHPadding, 4, kRowHPadding)));

  if (result.stats.items_skipped > 0 || result.stats.items_excluded > 0) {
    std::u16string detail_msg;
    if (result.stats.items_skipped > 0) {
      detail_msg +=
          base::UTF8ToUTF16(
              base::NumberToString(result.stats.items_skipped)) +
          u" unsupported or invalid items were skipped.";
    }
    if (result.stats.items_excluded > 0) {
      if (!detail_msg.empty()) detail_msg += u" ";
      detail_msg +=
          base::UTF8ToUTF16(
              base::NumberToString(result.stats.items_excluded)) +
          u" items (e.g. Reading List) were not included.";
    }

    auto* detail_label = AddChildView(
        std::make_unique<views::Label>(detail_msg));
    detail_label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    detail_label->SetEnabledColor(
        SkColorSetARGB(0x99, 0xED, 0xF2, 0xF5));
    detail_label->SetMultiLine(true);
    detail_label->SetMaximumWidth(kDialogWidth - 2 * kRowHPadding);
    detail_label->SetBorder(views::CreateEmptyBorder(
        gfx::Insets::TLBR(0, kRowHPadding, kRowHPadding, kRowHPadding)));
  }

  delegate_->SetButtons(static_cast<int>(ui::mojom::DialogButton::kOk));
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kOk, u"View Imported");
  delegate_->DialogModelChanged();
}

void AvoraImportDialogView::BuildArcResultUI(const ArcImportResult& result) {
  state_ = State::kResult;
  RemoveAllChildViews();
  AddHeader();
  profile_rows_.clear();
  space_combobox_ = nullptr;
  space_picker_ = nullptr;
  arc_spaces_note_ = nullptr;
  // Arc's import has no ImportedSource to reveal; the button just closes.
  post_import_source_id_.clear();

  // Created plus merged: a pin that landed in an existing Avora one was still
  // imported, and counting only fresh records would tell a re-importing user
  // nothing came across.
  const int tabs = result.items_created + result.items_updated;
  auto* label = AddChildView(MakeNote(
      u"\u2713 Imported " + Plural(tabs, u"pinned tab", u"pinned tabs") +
          u" from Arc.",
      0xFF, gfx::Insets::VH(kRowHPadding, kRowHPadding)));
  label->SetEnabledColor(kTextColor);

  std::u16string spaces;
  if (result.spaces_created > 0) {
    spaces = Plural(result.spaces_created, u"new Space", u"new Spaces");
  }
  if (result.spaces_updated > 0) {
    if (!spaces.empty()) spaces += u" and ";
    spaces += Plural(result.spaces_updated, u"existing Space",
                     u"existing Spaces") +
              u" updated";
  }
  if (!spaces.empty()) {
    AddChildView(MakeNote(
        spaces + u". Switch between them from the Spaces bar.", 0x99,
        gfx::Insets::TLBR(0, kRowHPadding, 4, kRowHPadding)));
  }

  if (result.stats.items_skipped > 0) {
    AddChildView(MakeNote(
        Plural(result.stats.items_skipped, u"unsupported item was",
               u"unsupported items were") +
            u" skipped.",
        0x99, gfx::Insets::TLBR(0, kRowHPadding, kRowHPadding, kRowHPadding)));
  }

  delegate_->SetButtons(static_cast<int>(ui::mojom::DialogButton::kOk));
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kOk, u"Done");
  delegate_->DialogModelChanged();
}

void AvoraImportDialogView::BuildMissingSourceUI(
    const std::string& browser,
    const std::string& profile_name) {
  state_ = State::kMissingSource;
  RemoveAllChildViews();
  AddHeader();
  profile_rows_.clear();
  space_combobox_ = nullptr;
  space_picker_ = nullptr;
  arc_spaces_note_ = nullptr;

  // Build the source label: "Chrome — Work" or just "This source".
  std::u16string source_label;
  if (!browser.empty()) {
    source_label = BrowserDisplayName(browser);
    if (!profile_name.empty()) {
      source_label += u" \u2014 " + base::UTF8ToUTF16(profile_name);
    }
  }

  std::u16string heading = source_label.empty()
      ? u"This source could not be found."
      : source_label;

  auto* heading_label = AddChildView(std::make_unique<views::Label>(heading));
  heading_label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  heading_label->SetEnabledColor(SkColorSetRGB(0xED, 0xF2, 0xF5));
  heading_label->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::VH(kRowHPadding, kRowHPadding)));

  std::u16string body = source_label.empty()
      ? u"The imported source may have been removed."
      : u"This browser profile could not be found. "
        u"It may have been removed or renamed.";

  auto* body_label = AddChildView(std::make_unique<views::Label>(body));
  body_label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  body_label->SetEnabledColor(SkColorSetARGB(0xCC, 0xED, 0xF2, 0xF5));
  body_label->SetMultiLine(true);
  body_label->SetMaximumWidth(kDialogWidth - 2 * kRowHPadding);
  body_label->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(0, kRowHPadding, 4, kRowHPadding)));

  auto* note = AddChildView(std::make_unique<views::Label>(
      u"Your existing imported bookmarks are still available."));
  note->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  note->SetEnabledColor(SkColorSetARGB(0x80, 0xED, 0xF2, 0xF5));
  note->SetMultiLine(true);
  note->SetMaximumWidth(kDialogWidth - 2 * kRowHPadding);
  note->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(0, kRowHPadding, kRowHPadding, kRowHPadding)));

  delegate_->SetButtons(
      static_cast<int>(ui::mojom::DialogButton::kOk) |
      static_cast<int>(ui::mojom::DialogButton::kCancel));
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kOk,
                            u"Choose Another Source");
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kCancel, u"Cancel");
  delegate_->DialogModelChanged();

  ResizeToPreferredSize();
}

void AvoraImportDialogView::BuildSafariExportFallbackUI() {
  state_ = State::kSafariExport;
  RemoveAllChildViews();
  AddHeader();
  profile_rows_.clear();
  space_combobox_ = nullptr;
  space_picker_ = nullptr;
  arc_spaces_note_ = nullptr;

  auto* heading = AddChildView(std::make_unique<views::Label>(
      u"Safari bookmarks require permission"));
  heading->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  heading->SetEnabledColor(SkColorSetRGB(0xED, 0xF2, 0xF5));
  heading->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(kRowHPadding, kRowHPadding, 8, kRowHPadding)));

  auto* body = AddChildView(std::make_unique<views::Label>(
      u"Avora cannot read Safari bookmarks directly. You can export "
      u"them from Safari instead:\n\n"
      u"1. In Safari, choose File \u2192 Export \u2192 Bookmarks\n"
      u"2. Save the file anywhere\n"
      u"3. Click \u201cImport Safari Export\u2026\u201d below"));
  body->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  body->SetEnabledColor(SkColorSetARGB(0xCC, 0xED, 0xF2, 0xF5));
  body->SetMultiLine(true);
  body->SetMaximumWidth(kDialogWidth - 2 * kRowHPadding);
  body->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(0, kRowHPadding, 12, kRowHPadding)));

  // Destination Space selector.
  auto* dest_label = AddChildView(std::make_unique<views::Label>(
      u"Add to Space"));
  dest_label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  dest_label->SetEnabledColor(SkColorSetARGB(0xCC, 0xED, 0xF2, 0xF5));
  dest_label->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(0, kRowHPadding, 4, kRowHPadding)));

  std::vector<std::u16string> space_names;
  size_t default_index = 0;
  const std::string active_space_id =
      window_space_state_ ? window_space_state_->active_space_id()
                          : std::string();
  for (size_t i = 0; i < spaces_.size(); i++) {
    space_names.push_back(base::UTF8ToUTF16(spaces_[i].name));
    if (spaces_[i].id == active_space_id) default_index = i;
  }

  auto combobox_model = std::make_unique<SpaceComboboxModel>(
      std::move(space_names));
  auto* combobox_container = AddChildView(
      std::make_unique<views::BoxLayoutView>());
  combobox_container->SetOrientation(
      views::BoxLayout::Orientation::kHorizontal);
  combobox_container->SetInsideBorderInsets(
      gfx::Insets::VH(0, kRowHPadding));
  auto combobox = std::make_unique<views::Combobox>(
      std::move(combobox_model));
  combobox->SetSelectedIndex(default_index);
  space_combobox_ = combobox_container->AddChildView(std::move(combobox));

  auto* spacer = AddChildView(std::make_unique<views::View>());
  spacer->SetPreferredSize(gfx::Size(kDialogWidth, 8));

  // Full Disk Access secondary note.
  auto* fda_note = AddChildView(std::make_unique<views::Label>(
      u"Alternatively, grant Avora Full Disk Access in System Settings."));
  fda_note->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  fda_note->SetEnabledColor(SkColorSetARGB(0x60, 0xED, 0xF2, 0xF5));
  fda_note->SetMultiLine(true);
  fda_note->SetMaximumWidth(kDialogWidth - 2 * kRowHPadding);
  fda_note->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(0, kRowHPadding, 8, kRowHPadding)));

  delegate_->SetButtons(
      static_cast<int>(ui::mojom::DialogButton::kOk) |
      static_cast<int>(ui::mojom::DialogButton::kCancel));
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kOk,
                            u"Import Safari Export\u2026");
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kCancel, u"Cancel");
  delegate_->DialogModelChanged();

  ResizeToPreferredSize();
}

void AvoraImportDialogView::OnImportClicked() {
  if (selected_.safari_export) {
    OpenSafariExportPicker();
    return;
  }
  if (selected_.browser_index >= browsers_.size()) return;

  const auto& browser_data = browsers_[selected_.browser_index];
  if (selected_.profile_index >= browser_data.profiles.size()) return;

  // Resolve selected Space.
  const size_t space_index =
      space_combobox_ ? space_combobox_->GetSelectedIndex().value_or(0) : 0;
  if (space_index >= spaces_.size()) return;

  // Arc Spaces import creates Avora Spaces itself, so it neither needs nor
  // honours the destination-Space picker.
  if (browser_data.browser == kArcSpacesBrowserId) {
    PrefService* prefs = browser_->GetProfile()->GetPrefs();
    SpaceManager arc_space_manager(prefs);
    PinnedItemsManager arc_pinned_items(prefs);
    PinnedFoldersManager arc_pinned_folders(prefs);
    ImportProvenanceStore arc_provenance(prefs);
    const ArcImportResult arc_result =
        AvoraImportCoordinator::ImportArcSidebar(
            ArcSidebarParser::DefaultSidebarPath(), &arc_space_manager,
            &arc_pinned_items, &arc_pinned_folders, &arc_provenance);
    if (!arc_result.success) {
      BuildErrorUI(base::UTF8ToUTF16(arc_result.error_message));
    } else {
      BuildArcResultUI(arc_result);
    }
    ResizeToPreferredSize();
    return;
  }

  const DetectedProfile& profile =
      browser_data.profiles[selected_.profile_index];
  const Space& space = spaces_[space_index];

  // Verify the Space still exists.
  Profile* browser_profile = browser_->GetProfile();
  SpaceManager space_manager(browser_profile->GetPrefs());
  if (!space_manager.GetSpaceById(space.id)) {
    BuildErrorUI(
        u"The selected Space was deleted. Please close this dialog and "
        u"select another destination.");
    ResizeToPreferredSize();
    return;
  }

  // Perform the import using the browser-neutral API.
  ImportedLinkStore store(browser_profile->GetPrefs());
  ImportResult result = AvoraImportCoordinator::ImportProfile(
      browser_data.browser, profile, space.id, &store);

  if (!result.success) {
    BuildErrorUI(base::UTF8ToUTF16(result.error_message));
  } else {
    post_import_source_id_ = result.source_id;
    BuildResultUI(result, browser_data.browser,
                  profile.display_name, space.name);
  }

  ResizeToPreferredSize();
}

bool AvoraImportDialogView::IsReimport() const {
  if (selected_.safari_export || SelectionIsArcSpaces()) return false;
  if (selected_.browser_index >= browsers_.size()) return false;
  const auto& browser_data = browsers_[selected_.browser_index];
  if (selected_.profile_index >= browser_data.profiles.size()) return false;

  const size_t space_index =
      space_combobox_ ? space_combobox_->GetSelectedIndex().value_or(0) : 0;
  if (space_index >= spaces_.size()) return false;

  const auto& profile = browser_data.profiles[selected_.profile_index];
  const std::string source_id =
      AvoraImportCoordinator::GenerateImportedSourceId(
          browser_data.browser, profile.directory_name, spaces_[space_index].id);

  Profile* browser_profile = browser_->GetProfile();
  ImportedLinkStore store(browser_profile->GetPrefs());
  return store.GetSourceById(source_id) != nullptr;
}

bool AvoraImportDialogView::SelectionIsArcSpaces() const {
  return !selected_.safari_export &&
         selected_.browser_index < browsers_.size() &&
         browsers_[selected_.browser_index].browser == kArcSpacesBrowserId;
}

std::u16string AvoraImportDialogView::AcceptButtonLabel() const {
  if (selected_.safari_export) {
    return u"Choose File\u2026";
  }
  if (SelectionIsArcSpaces()) {
    return u"Import " + Plural(arc_spaces_count_, u"Space", u"Spaces");
  }
  if (IsReimport()) {
    return u"Update Import";
  }
  if (selected_.browser_index < browsers_.size()) {
    const auto& profiles = browsers_[selected_.browser_index].profiles;
    if (selected_.profile_index < profiles.size()) {
      return u"Import " +
             Plural(profiles[selected_.profile_index].bookmark_count,
                    u"Bookmark", u"Bookmarks");
    }
  }
  return u"Import";
}

void AvoraImportDialogView::UpdateImportButtonLabel() {
  if (state_ != State::kSelection) return;
  delegate_->SetButtonLabel(ui::mojom::DialogButton::kOk, AcceptButtonLabel());
  delegate_->DialogModelChanged();
}

void AvoraImportDialogView::UpdateDestinationForSelection() {
  if (space_picker_ && arc_spaces_note_) {
    const bool arc = SelectionIsArcSpaces();
    space_picker_->SetVisible(!arc);
    arc_spaces_note_->SetVisible(arc);
    if (GetWidget()) {
      ResizeToPreferredSize();
    }
  }
  UpdateImportButtonLabel();
}

void AvoraImportDialogView::OnProfileSelected(ProfileSelection sel) {
  if (sel == selected_) {
    return;
  }

  selected_ = sel;

  for (auto& entry : profile_rows_) {
    static_cast<ProfileRow*>(entry.view.get())
        ->SetSelected(entry.selection == sel);
  }

  UpdateDestinationForSelection();
}

void AvoraImportDialogView::FileSelected(
    const ui::SelectedFileInfo& file,
    int index) {
  OnSafariExportFileSelected(file.path());
}

void AvoraImportDialogView::FileSelectionCanceled() {
  // User canceled the file picker — no changes.
}

void AvoraImportDialogView::OnSafariExportFileSelected(
    const base::FilePath& path) {
  // Resolve destination Space.
  const size_t space_index =
      space_combobox_ ? space_combobox_->GetSelectedIndex().value_or(0) : 0;
  if (space_index >= spaces_.size()) return;
  const auto& space = spaces_[space_index];

  Profile* browser_profile = browser_->GetProfile();
  ImportedLinkStore store(browser_profile->GetPrefs());

  ImportResult result = AvoraImportCoordinator::ImportHtmlFile(
      path, "safari", "default", "Exported Bookmarks",
      space.id, &store);

  if (!result.success) {
    BuildErrorUI(base::UTF8ToUTF16(result.error_message));
  } else {
    post_import_source_id_ = result.source_id;
    BuildResultUI(result, "safari", "Exported Bookmarks", space.name);
  }

  ResizeToPreferredSize();
}

BEGIN_METADATA(AvoraImportDialogView)
END_METADATA

}  // namespace avora
