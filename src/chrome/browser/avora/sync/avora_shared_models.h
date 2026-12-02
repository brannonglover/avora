// Copyright 2026 Avora. All rights reserved.

#ifndef CHROME_BROWSER_AVORA_SYNC_AVORA_SHARED_MODELS_H_
#define CHROME_BROWSER_AVORA_SYNC_AVORA_SHARED_MODELS_H_

#include <memory>
#include <set>
#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/scoped_observation.h"
#include "chrome/browser/avora/avora_pinned_folders.h"
#include "chrome/browser/avora/avora_sidebar_item.h"
#include "chrome/browser/avora/avora_space_manager.h"
#include "chrome/browser/avora/sync/avora_shared_store.h"
#include "components/prefs/pref_change_registrar.h"

class PrefRegistrySimple;
class PrefService;

namespace avora::sync {

// The shared rows that live in Avora's own models: Spaces (SpaceManager) and
// each Space's Favorites and pinned items (SidebarItemStore). Today tabs live
// in the tab strips instead and are handled by TabSyncService directly.
//
// Projecting turns the models into LocalRows for SharedStore to diff;
// applying writes changed server rows back into the models. Both models mint
// their own ids, so rows created from the server are linked to theirs.
//
// Pinned folders are `folder` rows, and a pinned item filed in one carries
// the folder's id as `parent_id`. Top-level pinned items and folders share
// one run of positions, the layout the sidebar draws (LayOutPinnedTopLevel);
// a folder's members have positions of their own. Whether a folder is
// expanded stays on each device.
class SharedModels : public SpaceManagerObserver,
                     public SidebarItemStore::Observer {
 public:
  // The projection scopes, for SharedStore::Reconcile().
  static constexpr char kSpacesScope[] = "spaces";
  static constexpr char kSidebarScope[] = "sidebar";

  // Identities (BrowserProfile ids) set aside at sign-out, so an account's
  // Spaces keep their website sign-ins when it signs in here again:
  // {user_id: {shared Space id: profile id}}.
  static constexpr char kParkedIdentitiesPref[] =
      "avora.sync.parked_identities";
  static void RegisterProfilePrefs(PrefRegistrySimple* registry);

  // Removes a pinned item, unmarking its open tab if it has one. Supplied by
  // the views layer, which owns the tab markers; without it the item is only
  // removed from the store.
  using PinnedItemRemover =
      base::RepeatingCallback<void(const std::string& item_id)>;

  // `on_changed` runs whenever the models change, including through this
  // class's own Apply().
  SharedModels(PrefService* prefs, base::RepeatingClosure on_changed);
  SharedModels(const SharedModels&) = delete;
  SharedModels& operator=(const SharedModels&) = delete;
  ~SharedModels() override;

  void set_pinned_item_remover(PinnedItemRemover remover) {
    pinned_item_remover_ = std::move(remover);
  }

  std::vector<LocalRow> ProjectSpaces() const;
  std::vector<LocalRow> ProjectSidebar() const;

  // First sign-in: links local Spaces to account Spaces of the same name, and
  // local Favorites and pinned items to account items of the same kind and
  // URL in the linked Space. A linked Space takes the account Space's parked
  // identity, if it has one.
  void LinkMatching(SharedStore& store);

  // Signing out of `user_id`: parks each Space's identity under the account
  // (by the Space's shared id), then removes every Space with its Favorites,
  // pinned items and pinned folders, leaving one empty Space with a new
  // identity, as on a fresh install.
  void ClearForSignOut(const SharedStore& store, const std::string& user_id);

  // Applies changed server rows: Spaces first, then folders, Favorites and
  // pinned items. Today rows are ignored.
  void Apply(SharedStore& store,
             const std::vector<SharedRow>& spaces,
             const std::vector<SharedRow>& items);

  // Folders used to sync only one way, so a device that showed the account's
  // pinned items flat may hold folder rows it never applied. Applies the
  // mirror's folders and pinned items to each Space that has no folders
  // here; a Space that has its own keeps them (TabSyncService then sends
  // them).
  void ApplyMirroredFolders(SharedStore& store);

  // The local id of a Space that exists here, or empty.
  std::string LocalSpaceId(const SharedStore& store,
                           const std::string& shared_space_id) const;

  SpaceManager& space_manager() { return space_manager_; }

 private:
  // SpaceManagerObserver:
  void OnSpacesChanged() override;
  // SidebarItemStore::Observer:
  void OnSidebarItemsChanged() override;
  void OnFoldersChanged();

  // A Space's pinned section as drawn: folders (members limited to the
  // Space's pinned items, each in at most one folder) and the top level.
  struct PinnedLayout {
    PinnedLayout();
    PinnedLayout(PinnedLayout&&);
    PinnedLayout& operator=(PinnedLayout&&);
    ~PinnedLayout();

    std::vector<PinnedFolder> folders;
    std::vector<PinnedTopLevelEntry> top;
  };
  PinnedLayout CurrentPinnedLayout(const std::string& space_id) const;

  void ApplySpaces(SharedStore& store, const std::vector<SharedRow>& rows);
  void ApplyItems(SharedStore& store, const std::vector<SharedRow>& rows);
  // Creates, renames, moves or removes the local folder for a folder row,
  // adding the Spaces whose layout it changed to `spaces`.
  void ApplyFolder(SharedStore& store,
                   const SharedRow& row,
                   std::set<std::string>& spaces);
  // Rearranges a Space's pinned section to the mirror: folder membership by
  // parent_id, order by position. Items and folders the account doesn't have
  // keep their membership and follow in their current order.
  void ArrangePinned(const SharedStore& store, const std::string& space_id);
  void RemoveItem(const SidebarItem& item);
  void RemoveSpace(const std::string& local_id);
  // A Space's Favorites, pinned items and pinned-folder data.
  void RemoveSpaceContents(const std::string& local_id);
  // The identity parked for `shared_space_id` of the store's account, taken
  // out of the pref; empty if there is none or it no longer exists.
  std::string TakeParkedIdentity(const SharedStore& store,
                                 const std::string& shared_space_id);

  raw_ptr<PrefService> prefs_;
  base::RepeatingClosure on_changed_;
  PinnedItemRemover pinned_item_remover_;
  SpaceManager space_manager_;
  SidebarItemStore item_store_;
  base::ScopedObservation<SpaceManager, SpaceManagerObserver>
      space_observation_{this};
  base::ScopedObservation<SidebarItemStore, SidebarItemStore::Observer>
      item_observation_{this};
  PrefChangeRegistrar folder_prefs_;
};

}  // namespace avora::sync

#endif  // CHROME_BROWSER_AVORA_SYNC_AVORA_SHARED_MODELS_H_
