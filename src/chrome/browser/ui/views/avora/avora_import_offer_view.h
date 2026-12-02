// Copyright 2026 Avora. All rights reserved.

#ifndef CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_IMPORT_OFFER_VIEW_H_
#define CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_IMPORT_OFFER_VIEW_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "chrome/browser/avora/import/bookmark_import_types.h"
#include "ui/views/view.h"
#include "ui/views/window/dialog_delegate.h"

class BrowserWindowInterface;

namespace avora {

class WindowSpaceState;

// A lightweight first-run dialog that detects installed browsers and
// offers to import bookmarks.  Shown once per profile; the pref
// avora.import_offered is set after display (accepted or dismissed).
//
// The user picks one browser from the list and clicks "Continue with
// <browser>", which opens the standard import dialog with that browser's
// first profile selected.  If "Not now", the dialog closes; Avora > Import
// from Another Browser… and the pinned section's context menu stay available
// for later use.
//
// This view is the contents view of a plain views::DialogDelegate rather
// than a views::DialogDelegateView subclass; see the comment on
// `delegate_` for the ownership contract.
// Command-line switch that suppresses the import offer.  Used by Avora's test
// binaries so they can run under a DCHECK build: the dialog can outlive the
// browser window whose WindowSpaceState it points at, and the resulting
// dangling raw_ptr aborts the whole test process.  Tracked separately from the
// Window Overlay work.
inline constexpr char kSuppressImportOfferSwitch[] =
    "avora-suppress-import-offer";

class AvoraImportOfferView : public views::View {
  METADATA_HEADER(AvoraImportOfferView, views::View)

 public:
  // Shows the offer dialog if appropriate (first run, browsers detected).
  // Returns true if the dialog was shown, false if suppressed.
  static bool MaybeShow(BrowserWindowInterface* browser,
                        WindowSpaceState* window_space_state);

  AvoraImportOfferView(std::unique_ptr<views::DialogDelegate> delegate,
                       BrowserWindowInterface* browser,
                       WindowSpaceState* window_space_state,
                       std::vector<DetectedBrowser> browsers);
  AvoraImportOfferView(const AvoraImportOfferView&) = delete;
  AvoraImportOfferView& operator=(const AvoraImportOfferView&) = delete;
  ~AvoraImportOfferView() override;

 private:
  // "We found 342 bookmarks in 4 browsers." -- built from `browsers_`, so the
  // header states what was actually detected instead of a fixed line.
  std::u16string SummaryText() const;

  // "Continue with Chrome" -- names the selected browser, so the primary
  // button says the next step is about that one browser.
  std::u16string ContinueButtonText() const;

  // A browser row was clicked: select it and relabel the primary button.
  void OnSourceSelected(size_t browser_index);

  // Avora draws its own footer buttons, so the presses are routed back through
  // the delegate rather than coming from Chromium's dialog buttons.
  void OnImportPressed();
  void OnDismissPressed();

  // Runs when the user presses "Continue with <browser>".  The dialog closes
  // once this returns.
  void OnAccept();

  // The DialogDelegate hosting this view.  Widget only holds a WeakPtr to
  // its delegate and never deletes it, and neither DeleteDelegate() nor the
  // SetOwnedByWidget()/RegisterDeleteDelegateCallback() hooks are available
  // to code outside //ui/views' friend lists.  Anchoring the delegate here
  // works because Widget always calls WidgetDelegate::DeleteDelegate()
  // before DestroyRootView(), so the delegate is still alive while the
  // Widget needs it and is torn down with the view hierarchy afterwards,
  // satisfying the "a WidgetDelegate must outlive its Widget" CHECK.
  std::unique_ptr<views::DialogDelegate> delegate_;

  raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<WindowSpaceState> window_space_state_;
  std::vector<DetectedBrowser> browsers_;

  // Index into `browsers_` of the selected row.
  std::optional<size_t> selected_browser_;

  struct SourceRowEntry {
    raw_ptr<views::View> view = nullptr;
    size_t browser_index = 0;
  };
  std::vector<SourceRowEntry> source_rows_;

  // The primary footer button, relabelled as the selection changes.
  raw_ptr<views::View> continue_button_ = nullptr;
};

}  // namespace avora

#endif  // CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_IMPORT_OFFER_VIEW_H_
