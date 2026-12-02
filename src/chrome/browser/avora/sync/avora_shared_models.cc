// Copyright 2026 Avora. All rights reserved.

#include "chrome/browser/avora/sync/avora_shared_models.h"

#include <algorithm>
#include <map>
#include <set>

#include "base/functional/bind.h"
#include "base/strings/string_util.h"
#include "chrome/browser/avora/avora_pinned_folders.h"
#include "chrome/browser/avora/avora_profile.h"
#include "chrome/browser/avora/avora_space_icons.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "url/gurl.h"

namespace avora::sync {

namespace {

constexpr char kSpacesContainer[] = "spaces";

const char* KindFor(SidebarItemType type) {
  return type == SidebarItemType::kFavorite ? kKindFavorite : kKindPinned;
}

std::optional<SidebarItemType> TypeForKind(std::string_view kind) {
  if (kind == kKindFavorite) {
    return SidebarItemType::kFavorite;
  }
  if (kind == kKindPinned) {
    return SidebarItemType::kPinned;
  }
  return std::nullopt;
}

bool IsShareableUrl(const std::string& url) {
  const GURL gurl(url);
  return gurl.is_valid() && gurl.SchemeIsHTTPOrHTTPS();
}

std::string StringColumn(const SharedRow& row, std::string_view column) {
  const std::string* value = row.columns.FindString(column);
  return value ? *value : std::string();
}

// Sorts rows the way SharedStore::ItemsIn() does: position, then id.
bool ByPosition(const SharedRow* a, const SharedRow* b) {
  const std::string* pa = a->columns.FindString("position");
  const std::string* pb = b->columns.FindString("position");
  const std::string_view sa = pa ? std::string_view(*pa) : std::string_view();
  const std::string_view sb = pb ? std::string_view(*pb) : std::string_view();
  return sa != sb ? sa < sb : a->id < b->id;
}

// A Space's own items of one type in order, without the global ones
// GetItems() adds.
std::vector<SidebarItem> SpaceItems(const SidebarItemStore& store,
                                    const std::string& space_id,
                                    SidebarItemType type) {
  std::vector<SidebarItem> items = store.GetItems(space_id, type);
  std::erase_if(items, [&](const SidebarItem& item) {
    return item.space_id != space_id;
  });
  return items;
}

bool SameFolders(const std::vector<PinnedFolder>& a,
                 const std::vector<PinnedFolder>& b) {
  if (a.size() != b.size()) {
    return false;
  }
  for (size_t i = 0; i < a.size(); ++i) {
    if (a[i].id != b[i].id || a[i].name != b[i].name ||
        a[i].expanded != b[i].expanded ||
        a[i].after_item_id != b[i].after_item_id ||
        a[i].ordered_item_ids != b[i].ordered_item_ids) {
      return false;
    }
  }
  return true;
}

}  // namespace

SharedModels::PinnedLayout::PinnedLayout() = default;
SharedModels::PinnedLayout::PinnedLayout(PinnedLayout&&) = default;
SharedModels::PinnedLayout& SharedModels::PinnedLayout::operator=(
    PinnedLayout&&) = default;
SharedModels::PinnedLayout::~PinnedLayout() = default;

SharedModels::SharedModels(PrefService* prefs, base::RepeatingClosure on_changed)
    : prefs_(prefs),
      on_changed_(std::move(on_changed)),
      space_manager_(prefs),
      item_store_(prefs) {
  space_observation_.Observe(&space_manager_);
  item_observation_.Observe(&item_store_);
  if (prefs_->FindPreference(PinnedFoldersManager::kPinnedFoldersBySpacePref)) {
    folder_prefs_.Init(prefs_);
    folder_prefs_.Add(PinnedFoldersManager::kPinnedFoldersBySpacePref,
                      base::BindRepeating(&SharedModels::OnFoldersChanged,
                                          base::Unretained(this)));
  }
}

SharedModels::~SharedModels() = default;

std::vector<LocalRow> SharedModels::ProjectSpaces() const {
  std::vector<LocalRow> rows;
  for (const Space& space : space_manager_.GetSpaces()) {
    LocalRow row;
    row.local_id = space.id;
    row.columns.Set("name", space.name);
    row.columns.Set("icon", space.icon);
    row.columns.Set("color", space.accent_color);
    row.columns.Set("theme", space.theme.Serialize());
    row.container = kSpacesContainer;
    row.index = space.order;
    rows.push_back(std::move(row));
  }
  return rows;
}

SharedModels::PinnedLayout SharedModels::CurrentPinnedLayout(
    const std::string& space_id) const {
  PinnedLayout layout;
  const std::vector<SidebarItem> pinned =
      SpaceItems(item_store_, space_id, SidebarItemType::kPinned);
  std::set<std::string> unfiled;
  for (const SidebarItem& item : pinned) {
    unfiled.insert(item.id);
  }
  // Only the Space's own pinned items, each in the first folder naming it,
  // as the sidebar draws them.
  for (PinnedFolder folder : GetPinnedFoldersForSpace(prefs_, space_id)) {
    std::erase_if(folder.ordered_item_ids,
                  [&](const std::string& id) { return !unfiled.erase(id); });
    layout.folders.push_back(std::move(folder));
  }
  std::vector<std::string> top_items;
  for (const SidebarItem& item : pinned) {
    if (unfiled.count(item.id)) {
      top_items.push_back(item.id);
    }
  }
  layout.top = LayOutPinnedTopLevel(top_items, layout.folders);
  return layout;
}

std::vector<LocalRow> SharedModels::ProjectSidebar() const {
  std::vector<LocalRow> rows;
  for (const Space& space : space_manager_.GetSpaces()) {
    for (const SidebarItem& item :
         SpaceItems(item_store_, space.id, SidebarItemType::kFavorite)) {
      if (!IsShareableUrl(item.url)) {
        continue;
      }
      LocalRow row;
      row.local_id = item.id;
      row.columns.Set("space_id", item.space_id);
      row.columns.Set("kind", kKindFavorite);
      row.columns.Set("url", item.url);
      row.columns.Set("title", item.title);
      row.container = item.space_id + "/" + kKindFavorite;
      row.index = item.order;
      rows.push_back(std::move(row));
    }

    std::map<std::string, SidebarItem> pinned;
    for (SidebarItem& item :
         SpaceItems(item_store_, space.id, SidebarItemType::kPinned)) {
      std::string id = item.id;
      pinned.emplace(std::move(id), std::move(item));
    }
    const auto add_pinned = [&](const std::string& item_id,
                                const std::string& folder_id,
                                const std::string& container, int index) {
      const auto it = pinned.find(item_id);
      if (it == pinned.end() || !IsShareableUrl(it->second.url)) {
        return;
      }
      LocalRow row;
      row.local_id = item_id;
      row.columns.Set("space_id", space.id);
      row.columns.Set("kind", kKindPinned);
      row.columns.Set("parent_id", folder_id.empty() ? base::Value()
                                                     : base::Value(folder_id));
      row.columns.Set("url", it->second.url);
      row.columns.Set("title", it->second.title);
      row.container = container;
      row.index = index;
      rows.push_back(std::move(row));
    };

    // Folders and top-level items share the top level's positions, so a
    // folder can sit between two pins on every device.
    const PinnedLayout layout = CurrentPinnedLayout(space.id);
    const std::string top_container = space.id + "/" + kKindPinned;
    std::map<std::string, const PinnedFolder*> folders;
    for (const PinnedFolder& folder : layout.folders) {
      folders.emplace(folder.id, &folder);
    }
    for (size_t i = 0; i < layout.top.size(); ++i) {
      const PinnedTopLevelEntry& entry = layout.top[i];
      if (!entry.is_folder) {
        add_pinned(entry.id, std::string(), top_container, static_cast<int>(i));
        continue;
      }
      const PinnedFolder& folder = *folders.at(entry.id);
      LocalRow row;
      row.local_id = folder.id;
      row.columns.Set("space_id", space.id);
      row.columns.Set("kind", kKindFolder);
      row.columns.Set("parent_id", base::Value());
      row.columns.Set("url", std::string());
      row.columns.Set("title", folder.name);
      row.container = top_container;
      row.index = static_cast<int>(i);
      rows.push_back(std::move(row));
      for (size_t j = 0; j < folder.ordered_item_ids.size(); ++j) {
        add_pinned(folder.ordered_item_ids[j], folder.id,
                   top_container + "/" + folder.id, static_cast<int>(j));
      }
    }
  }
  return rows;
}

// static
void SharedModels::RegisterProfilePrefs(PrefRegistrySimple* registry) {
  registry->RegisterDictionaryPref(kParkedIdentitiesPref);
}

void SharedModels::LinkMatching(SharedStore& store) {
  std::set<std::string> taken;
  for (const Space& space : space_manager_.GetSpaces()) {
    for (const SharedRow* row : store.Rows(SharedTable::kSpaces)) {
      if (row->deleted || taken.count(row->id)) {
        continue;
      }
      if (base::EqualsCaseInsensitiveASCII(StringColumn(*row, "name"),
                                           space.name)) {
        const std::string shared_id = row->id;
        store.Link(SharedTable::kSpaces, shared_id, space.id);
        taken.insert(shared_id);
        // This Space is the account's now, so it browses as the account's
        // Space did when it was last here.
        const std::string parked = TakeParkedIdentity(store, shared_id);
        if (!parked.empty()) {
          space_manager_.AdoptIdentity(space.id, parked);
        }
        break;
      }
    }
  }

  // Folders by name within the linked Space, as the phone matches them.
  taken.clear();
  for (const Space& space : space_manager_.GetSpaces()) {
    const std::string shared_space =
        store.ToShared(SharedTable::kSpaces, space.id);
    for (const PinnedFolder& folder :
         GetPinnedFoldersForSpace(prefs_, space.id)) {
      for (const SharedRow* row : store.ItemsIn(shared_space, kKindFolder)) {
        if (!taken.count(row->id) &&
            StringColumn(*row, "title") == folder.name) {
          store.Link(SharedTable::kItems, row->id, folder.id);
          taken.insert(row->id);
          break;
        }
      }
    }
  }

  taken.clear();
  for (const SidebarItem& item : item_store_.GetAllItems()) {
    if (item.type != SidebarItemType::kFavorite &&
        item.type != SidebarItemType::kPinned) {
      continue;
    }
    const std::string shared_space =
        store.ToShared(SharedTable::kSpaces, item.space_id);
    for (const SharedRow* row : store.ItemsIn(shared_space, KindFor(item.type))) {
      if (!taken.count(row->id) && StringColumn(*row, "url") == item.url) {
        store.Link(SharedTable::kItems, row->id, item.id);
        taken.insert(row->id);
        break;
      }
    }
  }
}

std::string SharedModels::LocalSpaceId(const SharedStore& store,
                                        const std::string& shared_space_id) const {
  const std::string local = store.ToLocal(SharedTable::kSpaces, shared_space_id);
  return space_manager_.GetSpaceById(local) ? local : std::string();
}

void SharedModels::Apply(SharedStore& store,
                         const std::vector<SharedRow>& spaces,
                         const std::vector<SharedRow>& items) {
  ApplySpaces(store, spaces);
  ApplyItems(store, items);
}

void SharedModels::ApplySpaces(SharedStore& store,
                               const std::vector<SharedRow>& rows) {
  if (rows.empty()) {
    return;
  }
  for (const SharedRow& row : rows) {
    const std::string local = store.ToLocal(SharedTable::kSpaces, row.id);
    const Space* existing = space_manager_.GetSpaceById(local);
    if (row.deleted) {
      if (existing) {
        RemoveSpace(local);
      }
      continue;
    }
    const std::string name = StringColumn(row, "name");
    const std::string icon = StringColumn(row, "icon");
    const std::string color = StringColumn(row, "color");
    // A server without the theme column, or a row written before it, says
    // nothing about the theme -- which is not the same as clearing it.
    const std::string* theme = row.columns.FindString("theme");
    std::string target = local;
    if (existing) {
      if (existing->name != name || existing->icon != icon ||
          existing->accent_color != color) {
        space_manager_.UpdateSpace(local, name, icon, color);
      }
    } else {
      target = space_manager_.CreateSpace(name.empty() ? "Space" : name, icon,
                                          TakeParkedIdentity(store, row.id),
                                          color);
      store.Link(SharedTable::kSpaces, row.id, target);
    }
    if (theme) {
      space_manager_.SetSpaceTheme(target, SpaceTheme::Parse(*theme));
    }
  }

  // Order: the shared Spaces in position order, then any this device has
  // that the account doesn't (yet).
  std::vector<const SharedRow*> ordered;
  for (const SharedRow* row : store.Rows(SharedTable::kSpaces)) {
    if (!row->deleted) {
      ordered.push_back(row);
    }
  }
  std::sort(ordered.begin(), ordered.end(),
            [](const SharedRow* a, const SharedRow* b) {
              const std::string pa = StringColumn(*a, "position");
              const std::string pb = StringColumn(*b, "position");
              return pa != pb ? pa < pb : a->id < b->id;
            });
  std::vector<std::string> wanted;
  for (const SharedRow* row : ordered) {
    const std::string local = store.ToLocal(SharedTable::kSpaces, row->id);
    if (space_manager_.GetSpaceById(local)) {
      wanted.push_back(local);
    }
  }
  std::vector<std::string> current;
  for (const Space& space : space_manager_.GetSpaces()) {
    current.push_back(space.id);
  }
  std::vector<std::string> current_shared;
  for (const std::string& id : current) {
    if (std::ranges::contains(wanted, id)) {
      current_shared.push_back(id);
    }
  }
  if (current_shared != wanted) {
    for (size_t i = 0; i < wanted.size(); ++i) {
      space_manager_.ReorderSpace(wanted[i], static_cast<int>(i));
    }
  }
}

void SharedModels::ApplyItems(SharedStore& store,
                              const std::vector<SharedRow>& rows) {
  // Folders first, so the pinned items filed in them have somewhere to go.
  std::vector<const SharedRow*> ordered;
  for (const SharedRow& row : rows) {
    ordered.push_back(&row);
  }
  std::stable_partition(ordered.begin(), ordered.end(),
                        [](const SharedRow* row) {
                          return StringColumn(*row, "kind") == kKindFolder;
                        });

  std::set<std::string> favorite_spaces;  // Shared Space ids.
  std::set<std::string> pinned_spaces;    // Local Space ids.
  for (const SharedRow* row_ptr : ordered) {
    const SharedRow& row = *row_ptr;
    if (StringColumn(row, "kind") == kKindFolder) {
      ApplyFolder(store, row, pinned_spaces);
      continue;
    }
    const std::optional<SidebarItemType> type =
        TypeForKind(StringColumn(row, "kind"));
    const std::string local = store.ToLocal(SharedTable::kItems, row.id);
    // A copy: the store's pointers don't survive its next write.
    std::optional<SidebarItem> existing;
    if (const SidebarItem* item = item_store_.GetItemById(local);
        item && (item->type == SidebarItemType::kFavorite ||
                 item->type == SidebarItemType::kPinned)) {
      existing = *item;
    }

    // Deleted, or no longer a Favorite or pinned item (it became a today
    // tab, which TabSyncService opens).
    if (row.deleted || !type) {
      if (existing) {
        if (existing->type == SidebarItemType::kPinned) {
          pinned_spaces.insert(existing->space_id);
        }
        RemoveItem(*existing);
      }
      continue;
    }

    const std::string space_id =
        LocalSpaceId(store, StringColumn(row, "space_id"));
    const std::string url = StringColumn(row, "url");
    if (space_id.empty() || !IsShareableUrl(url)) {
      continue;
    }
    if (*type == SidebarItemType::kFavorite) {
      favorite_spaces.insert(StringColumn(row, "space_id"));
    } else {
      pinned_spaces.insert(space_id);
    }
    const std::string title = StringColumn(row, "title");

    if (!existing) {
      const std::string created =
          item_store_.AddItem(space_id, *type, url, title);
      store.Link(SharedTable::kItems, row.id, created);
      continue;
    }
    if (existing->type == SidebarItemType::kPinned) {
      // Leaving its Space or the pinned section takes it out of its folder.
      pinned_spaces.insert(existing->space_id);
    }
    if (existing->space_id != space_id) {
      item_store_.MoveItemToSpace(local, space_id);
    }
    if (existing->type != *type) {
      item_store_.SetItemType(local, *type);
    }
    if (existing->url != url) {
      // Edited elsewhere (a pin's "Edit URL…").  Changed in place: replacing
      // the item would give it a new id, dropping its folder membership,
      // its custom name and the link to any tab open for it here.
      item_store_.SetItemUrlAndTitle(local, url, title);
    } else if (existing->title != title) {
      item_store_.SetItemTitle(local, title);
    }
  }

  // Favorites: shared rows by position, then local items the account doesn't
  // have yet.
  for (const std::string& shared_space : favorite_spaces) {
    const std::string space_id = LocalSpaceId(store, shared_space);
    if (space_id.empty()) {
      continue;
    }
    std::vector<std::string> wanted;
    for (const SharedRow* row : store.ItemsIn(shared_space, kKindFavorite)) {
      const std::string local = store.ToLocal(SharedTable::kItems, row->id);
      const SidebarItem* item = item_store_.GetItemById(local);
      if (item && item->space_id == space_id &&
          item->type == SidebarItemType::kFavorite) {
        wanted.push_back(local);
      }
    }
    std::vector<std::string> ordered_ids = wanted;
    std::vector<std::string> current_ids;
    for (const SidebarItem& item :
         SpaceItems(item_store_, space_id, SidebarItemType::kFavorite)) {
      current_ids.push_back(item.id);
      if (!std::ranges::contains(wanted, item.id)) {
        ordered_ids.push_back(item.id);
      }
    }
    if (ordered_ids != current_ids) {
      item_store_.ReorderItems(ordered_ids);
    }
  }

  for (const std::string& space_id : pinned_spaces) {
    if (space_manager_.GetSpaceById(space_id)) {
      ArrangePinned(store, space_id);
    }
  }
}

void SharedModels::ApplyFolder(SharedStore& store,
                               const SharedRow& row,
                               std::set<std::string>& spaces) {
  const std::string local = store.ToLocal(SharedTable::kItems, row.id);
  // Where the folder is now, if anywhere.
  std::string current_space;
  for (const Space& space : space_manager_.GetSpaces()) {
    for (const PinnedFolder& folder :
         GetPinnedFoldersForSpace(prefs_, space.id)) {
      if (folder.id == local) {
        current_space = space.id;
        break;
      }
    }
    if (!current_space.empty()) {
      break;
    }
  }

  const std::string space_id =
      row.deleted ? std::string()
                  : LocalSpaceId(store, StringColumn(row, "space_id"));
  std::optional<PinnedFolder> moving;
  if (!current_space.empty() && current_space != space_id) {
    // Deleted, or now in another Space. Its members stay pinned: removing a
    // folder files them back at the top level, as deleting one here does.
    std::vector<PinnedFolder> folders =
        GetPinnedFoldersForSpace(prefs_, current_space);
    auto it = std::ranges::find(folders, local, &PinnedFolder::id);
    moving = std::move(*it);
    moving->ordered_item_ids.clear();
    moving->after_item_id.reset();
    folders.erase(it);
    SetPinnedFoldersForSpace(prefs_, current_space, folders);
    spaces.insert(current_space);
  }
  if (space_id.empty()) {
    return;
  }

  const std::string title = StringColumn(row, "title");
  const std::string name = title.empty() ? "Untitled" : title;
  std::vector<PinnedFolder> folders =
      GetPinnedFoldersForSpace(prefs_, space_id);
  auto it = std::ranges::find(folders, local, &PinnedFolder::id);
  if (it == folders.end()) {
    PinnedFolder folder = moving ? std::move(*moving) : PinnedFolder();
    // Unlinked ids are the same on both sides, so a folder made from a row
    // simply takes the row's id.
    folder.id = local;
    folder.name = name;
    folders.push_back(std::move(folder));
  } else if (it->name != name) {
    it->name = name;
  } else {
    spaces.insert(space_id);
    return;
  }
  SetPinnedFoldersForSpace(prefs_, space_id, folders);
  spaces.insert(space_id);
}

void SharedModels::ArrangePinned(const SharedStore& store,
                                 const std::string& space_id) {
  const PinnedLayout current = CurrentPinnedLayout(space_id);
  const std::string shared_space =
      store.ToShared(SharedTable::kSpaces, space_id);

  std::set<std::string> folder_ids;
  std::map<std::string, std::string> folder_of;  // item -> folder
  for (const PinnedFolder& folder : current.folders) {
    folder_ids.insert(folder.id);
    for (const std::string& id : folder.ordered_item_ids) {
      folder_of[id] = folder.id;
    }
  }
  std::set<std::string> pinned_ids;
  for (const SidebarItem& item :
       SpaceItems(item_store_, space_id, SidebarItemType::kPinned)) {
    pinned_ids.insert(item.id);
  }

  // The account's rows for this Space, by local id. The mirror carries this
  // device's unsent changes too, so it is the layout as it stands.
  std::map<std::string, const SharedRow*> row_of;
  for (const SharedRow* row : store.ItemsIn(shared_space, kKindPinned)) {
    const std::string local = store.ToLocal(SharedTable::kItems, row->id);
    if (!pinned_ids.count(local)) {
      continue;
    }
    row_of[local] = row;
    const std::string parent = StringColumn(*row, "parent_id");
    const std::string local_parent =
        parent.empty() ? std::string()
                       : store.ToLocal(SharedTable::kItems, parent);
    if (folder_ids.count(local_parent)) {
      folder_of[local] = local_parent;
    } else {
      folder_of.erase(local);
    }
  }
  for (const SharedRow* row : store.ItemsIn(shared_space, kKindFolder)) {
    const std::string local = store.ToLocal(SharedTable::kItems, row->id);
    if (folder_ids.count(local)) {
      row_of[local] = row;
    }
  }

  // Sorts `ids` by the account's positions; ids it has no row for follow in
  // the order given.
  const auto arrange = [&](const std::vector<std::string>& ids) {
    std::vector<std::string> shared;
    std::vector<std::string> local_only;
    for (const std::string& id : ids) {
      (row_of.count(id) ? shared : local_only).push_back(id);
    }
    std::stable_sort(shared.begin(), shared.end(),
                     [&](const std::string& a, const std::string& b) {
                       return ByPosition(row_of.at(a), row_of.at(b));
                     });
    shared.insert(shared.end(), local_only.begin(), local_only.end());
    return shared;
  };

  // The top level: what was there, then what has just left a folder, in item
  // order.
  std::vector<std::string> top_ids;
  std::set<std::string> folder_entries(folder_ids);
  for (const PinnedTopLevelEntry& entry : current.top) {
    if (entry.is_folder || !folder_of.count(entry.id)) {
      top_ids.push_back(entry.id);
    }
  }
  for (const SidebarItem& item :
       SpaceItems(item_store_, space_id, SidebarItemType::kPinned)) {
    if (!folder_of.count(item.id) && !std::ranges::contains(top_ids, item.id)) {
      top_ids.push_back(item.id);
    }
  }
  std::vector<PinnedTopLevelEntry> top;
  for (const std::string& id : arrange(top_ids)) {
    top.push_back({folder_entries.count(id) > 0, id});
  }

  // Each folder's members: who was there, then who has just arrived, in item
  // order.
  std::map<std::string, PinnedFolder> by_id;
  for (const PinnedFolder& folder : current.folders) {
    by_id.emplace(folder.id, folder);
  }
  for (auto& [id, folder] : by_id) {
    std::vector<std::string> members;
    for (const std::string& item : folder.ordered_item_ids) {
      if (folder_of.count(item) && folder_of.at(item) == id) {
        members.push_back(item);
      }
    }
    for (const SidebarItem& item :
         SpaceItems(item_store_, space_id, SidebarItemType::kPinned)) {
      if (folder_of.count(item.id) && folder_of.at(item.id) == id &&
          !std::ranges::contains(members, item.id)) {
        members.push_back(item.id);
      }
    }
    folder.ordered_item_ids = arrange(members);
  }

  std::vector<PinnedFolder> folders;
  std::vector<std::string> item_order;
  for (const PinnedTopLevelEntry& entry : top) {
    if (!entry.is_folder) {
      item_order.push_back(entry.id);
    }
  }
  for (const FolderPlacement& placement : FolderPlacementsForLayout(top)) {
    folders.push_back(by_id.at(placement.folder_id));
  }
  // The anchors folders already have, where they still draw this layout: a
  // folder left at the end stays there as pins are added, rather than being
  // tied to whichever pin is last today.
  if (LayOutPinnedTopLevel(item_order, folders) != top) {
    const std::vector<FolderPlacement> placements =
        FolderPlacementsForLayout(top);
    for (size_t i = 0; i < folders.size(); ++i) {
      folders[i].after_item_id = placements[i].after_item_id;
    }
  }
  for (const PinnedFolder& folder : folders) {
    item_order.insert(item_order.end(), folder.ordered_item_ids.begin(),
                      folder.ordered_item_ids.end());
  }

  // Written only when something moved, so a no-op apply notifies no one.
  if (!SameFolders(folders, GetPinnedFoldersForSpace(prefs_, space_id))) {
    SetPinnedFoldersForSpace(prefs_, space_id, folders);
  }
  std::vector<std::string> current_order;
  for (const SidebarItem& item :
       SpaceItems(item_store_, space_id, SidebarItemType::kPinned)) {
    current_order.push_back(item.id);
  }
  if (item_order != current_order) {
    item_store_.ReorderItems(item_order);
  }
}

void SharedModels::ApplyMirroredFolders(SharedStore& store) {
  std::vector<SharedRow> rows;
  for (const SharedRow* row : store.Rows(SharedTable::kItems)) {
    const std::string kind = StringColumn(*row, "kind");
    if (row->deleted || (kind != kKindFolder && kind != kKindPinned)) {
      continue;
    }
    const std::string space_id =
        LocalSpaceId(store, StringColumn(*row, "space_id"));
    if (space_id.empty() ||
        !GetPinnedFoldersForSpace(prefs_, space_id).empty()) {
      continue;
    }
    rows.push_back(row->Clone());
  }
  ApplyItems(store, rows);
}

void SharedModels::RemoveItem(const SidebarItem& item) {
  if (item.type == SidebarItemType::kPinned && pinned_item_remover_) {
    pinned_item_remover_.Run(item.id);
  }
  if (item.type == SidebarItemType::kPinned) {
    std::vector<PinnedFolder> folders =
        GetPinnedFoldersForSpace(prefs_, item.space_id);
    bool filed = false;
    for (PinnedFolder& folder : folders) {
      filed |= std::erase(folder.ordered_item_ids, item.id) > 0;
    }
    if (filed) {
      SetPinnedFoldersForSpace(prefs_, item.space_id, folders);
    }
  }
  if (item_store_.GetItemById(item.id)) {
    item_store_.RemoveItem(item.id);
  }
}

void SharedModels::RemoveSpace(const std::string& local_id) {
  // As deleting a Space from the Spaces bar does: its sidebar items and
  // pinned-folder data go with it. SpaceManager refuses to remove the last
  // Space, which then simply stays.
  if (space_manager_.GetSpaces().size() <= 1) {
    return;
  }
  RemoveSpaceContents(local_id);
  space_manager_.RemoveSpace(local_id);
}

void SharedModels::RemoveSpaceContents(const std::string& local_id) {
  item_store_.RemoveItemsForSpace(local_id);
  {
    ScopedDictPrefUpdate folders(
        prefs_, PinnedFoldersManager::kPinnedFoldersBySpacePref);
    folders->Remove(local_id);
  }
  {
    ScopedDictPrefUpdate titles(
        prefs_, PinnedFoldersManager::kPinnedTabTitlesBySpacePref);
    titles->Remove(local_id);
  }
}

void SharedModels::ClearForSignOut(const SharedStore& store,
                                   const std::string& user_id) {
  const std::vector<Space> spaces = space_manager_.GetSpaces();
  if (!user_id.empty()) {
    ScopedDictPrefUpdate parked(prefs_, kParkedIdentitiesPref);
    base::DictValue* account = parked->EnsureDict(user_id);
    for (const Space& space : spaces) {
      if (!space.profile_id.empty()) {
        account->Set(store.ToShared(SharedTable::kSpaces, space.id),
                     space.profile_id);
      }
    }
  }
  // Made before the others go, so there is always a Space, and given a new
  // identity: none of the account's sign-ins may carry over to it.
  const std::string fresh = space_manager_.CreateSpace(
      "Default Space", NextDefaultSpaceIconId(0), std::string(),
      NextDefaultSpaceAccentColor(0));
  space_manager_.ActivateSpace(fresh);
  for (const Space& space : spaces) {
    RemoveSpaceContents(space.id);
    if (user_id.empty()) {
      space_manager_.RemoveSpace(space.id);
    } else {
      space_manager_.RemoveSpaceKeepingIdentity(space.id);
    }
  }
}

std::string SharedModels::TakeParkedIdentity(
    const SharedStore& store,
    const std::string& shared_space_id) {
  const base::DictValue* account =
      prefs_->GetDict(kParkedIdentitiesPref).FindDict(store.user_id());
  const std::string* found =
      account ? account->FindString(shared_space_id) : nullptr;
  if (!found) {
    return std::string();
  }
  const std::string profile_id = *found;
  {
    ScopedDictPrefUpdate parked(prefs_, kParkedIdentitiesPref);
    base::DictValue* entry = parked->FindDict(store.user_id());
    entry->Remove(shared_space_id);
    if (entry->empty()) {
      parked->Remove(store.user_id());
    }
  }
  // Not one a Space here already uses, and one that still exists.
  if (!space_manager_.GetSpacesForProfile(profile_id).empty() ||
      !BrowserProfileStore(prefs_).GetProfileById(profile_id)) {
    return std::string();
  }
  return profile_id;
}

void SharedModels::OnSpacesChanged() {
  on_changed_.Run();
}

void SharedModels::OnSidebarItemsChanged() {
  on_changed_.Run();
}

void SharedModels::OnFoldersChanged() {
  on_changed_.Run();
}

}  // namespace avora::sync
