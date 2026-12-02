// Copyright 2026 Avora. All rights reserved.

#ifndef CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_IMPORT_DIALOG_VIEW_H_
#define CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_IMPORT_DIALOG_VIEW_H_

#include <memory>
#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "chrome/browser/avora/avora_space.h"
#include "chrome/browser/avora/import/avora_import_coordinator.h"
#include "chrome/browser/avora/import/bookmark_import_types.h"
#include "ui/shell_dialogs/select_file_dialog.h"
#include "ui/views/controls/combobox/combobox.h"
#include "ui/views/view.h"
#include "ui/views/window/dialog_delegate.h"

class BrowserWindowInterface;
class PrefService;

namespace avora {

class ImportedLinkStore;
class WindowSpaceState;

// A modal dialog that lets the user import bookmarks from supported
// browsers (Chrome, Edge, Firefox, Safari) into an Avora Space.
//
// Flow:
//   1. Detection  — detects all supported browsers.
//   2. Selection  — user picks a browser/profile and destination Space.
//   3. Import     — parses the selected profile via the coordinator.
//   4. Result     — shows imported count and any skipped items.
//
// Safari-specific: if Safari data is detected but macOS TCC blocks
// access, the dialog shows a permission-denied notice instead of
// a selectable profile row.
//
// The Imported sidebar section updates automatically through the
// ImportedLinkStore observer — this dialog does not touch the view.
//
// This view is the contents view of a plain views::DialogDelegate rather
// than a views::DialogDelegateView subclass; see the comment on
// `delegate_` for the ownership contract.
class AvoraImportDialogView : public views::View,
                              public ui::SelectFileDialog::Listener {
  METADATA_HEADER(AvoraImportDialogView, views::View)

 public:
  // Callback invoked with the source_id after a successful import when
  // the user clicks "View Imported".
  using RevealCallback = base::OnceCallback<void(const std::string&)>;

  // `pre_select_browser` (a browser id such as "chrome") selects that
  // browser's first importable profile, for when the user already picked a
  // browser in the first-run offer.  `pre_select_source_id` wins over it.
  static void Show(BrowserWindowInterface* browser,
                   WindowSpaceState* window_space_state,
                   RevealCallback on_reveal = RevealCallback(),
                   const std::string& pre_select_source_id = std::string(),
                   const std::string& pre_select_browser = std::string());

  AvoraImportDialogView(std::unique_ptr<views::DialogDelegate> delegate,
                        BrowserWindowInterface* browser,
                        WindowSpaceState* window_space_state,
                        RevealCallback on_reveal,
                        const std::string& pre_select_source_id,
                        const std::string& pre_select_browser);
  AvoraImportDialogView(const AvoraImportDialogView&) = delete;
  AvoraImportDialogView& operator=(const AvoraImportDialogView&) = delete;
  ~AvoraImportDialogView() override;

  // Returns a human-readable display name for a browser identifier.
  static std::u16string BrowserDisplayName(const std::string& browser);

  // ui::SelectFileDialog::Listener:
  void FileSelected(const ui::SelectedFileInfo& file,
                    int index) override;
  void FileSelectionCanceled() override;

 private:
  // Identity of a selectable row: browser index + profile index.
  // `safari_export` marks the "Exported bookmarks file" row offered when
  // Safari's own data is blocked; importing it opens a file picker.
  struct ProfileSelection {
    size_t browser_index = 0;
    size_t profile_index = 0;
    bool safari_export = false;

    bool operator==(const ProfileSelection&) const = default;
  };

  enum class State {
    kSelection,
    kResult,
    kError,
    kSafariExport,
    kMissingSource,
  };

  // Runs when the user presses the dialog's accept button.  Returns true to
  // let the dialog close, false to keep it open (the selection, Safari
  // export and missing-source states all stay open and advance instead).
  bool OnAccept();

  // Resizes the hosting Widget to this view's preferred size after the
  // contents have been rebuilt.
  void ResizeToPreferredSize();

  // Avora's own title at the top of every state; see the constructor for why
  // the window does not draw one.
  void AddHeader();

  void BuildSelectionUI();
  void BuildErrorUI(const std::u16string& message);
  void BuildResultUI(const ImportResult& result,
                     const std::string& browser_name,
                     const std::string& profile_name,
                     const std::string& space_name);
  void BuildArcResultUI(const ArcImportResult& result);
  void BuildSafariExportFallbackUI();
  void BuildMissingSourceUI(const std::string& browser,
                            const std::string& profile_name);
  void OnImportClicked();
  void OpenSafariExportPicker();
  void OnSafariExportFileSelected(const base::FilePath& path);
  void OnProfileSelected(ProfileSelection sel);
  void UpdateImportButtonLabel();
  bool IsReimport() const;

  // True when the selection is Arc's Spaces and pinned tabs, which create
  // their own Spaces and so have no destination Space.
  bool SelectionIsArcSpaces() const;

  // Swaps the destination Space picker for the Arc note (or back) to match
  // the selection, and relabels the import button.
  void UpdateDestinationForSelection();

  // Text for the import button, naming what pressing it will bring in.
  std::u16string AcceptButtonLabel() const;

  // Scrolls the profile list so the selected row is visible.  Called once the
  // dialog is shown, since rows have no bounds before the first layout.
  void ScrollSelectionIntoView();

  // The DialogDelegate hosting this view.  Widget only holds a WeakPtr to
  // its delegate and never deletes it, and neither DeleteDelegate() nor the
  // SetOwnedByWidget()/RegisterDeleteDelegateCallback() hooks are available
  // to code outside //ui/views' friend lists.  Anchoring the delegate here
  // works because Widget always calls WidgetDelegate::DeleteDelegate()
  // before DestroyRootView(), so the delegate is still alive while the
  // Widget needs it and is torn down with the view hierarchy afterwards,
  // satisfying the "a WidgetDelegate must outlive its Widget" CHECK.
  std::unique_ptr<views::DialogDelegate> delegate_;

  State state_ = State::kSelection;
  raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<WindowSpaceState> window_space_state_;

  // All detected browsers with their profiles.
  std::vector<DetectedBrowser> browsers_;

  // Available Avora Spaces for the destination selector.
  std::vector<Space> spaces_;

  // Currently selected browser/profile.
  ProfileSelection selected_;

  // Space combobox.
  raw_ptr<views::Combobox> space_combobox_ = nullptr;

  // The "Add to Space" label + combobox, and the note shown in its place
  // when Arc's Spaces are selected.
  raw_ptr<views::View> space_picker_ = nullptr;
  raw_ptr<views::View> arc_spaces_note_ = nullptr;

  // Number of Spaces in Arc's sidebar, for the Arc row and button.
  int arc_spaces_count_ = 0;

  // Profile selection row views (for highlighting the selected one).
  // Each entry maps to a ProfileSelection stored alongside.
  struct ProfileRowEntry {
    raw_ptr<views::View> view = nullptr;
    ProfileSelection selection;
  };
  std::vector<ProfileRowEntry> profile_rows_;

  // Source ID from the last successful import, for "View Imported".
  std::string post_import_source_id_;

  // Callback to reveal the imported source in the originating window.
  RevealCallback on_reveal_;

  // If non-empty, the dialog pre-selects the profile/Space matching
  // this persisted source ID (for "Update Import" from source headers).
  std::string pre_select_source_id_;

  // If non-empty, the browser id whose first profile is pre-selected.
  std::string pre_select_browser_;

  // File picker for Safari export import.
  scoped_refptr<ui::SelectFileDialog> select_file_dialog_;
};

}  // namespace avora

#endif  // CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_IMPORT_DIALOG_VIEW_H_
