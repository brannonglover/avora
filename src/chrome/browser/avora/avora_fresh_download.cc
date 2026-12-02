// Copyright 2026 Avora. All rights reserved.

#include "chrome/browser/avora/avora_fresh_download.h"

#include <string_view>

#include "base/files/file_path.h"
#include "build/build_config.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"

#if BUILDFLAG(IS_MAC)
#include <sys/xattr.h>

#include "base/apple/bundle_locations.h"
#endif

namespace avora {

namespace {

// The quarantine record, less its flags, of the last download that was
// welcomed.
constexpr char kWelcomedDownload[] = "avora.welcomed_download";

}  // namespace

void RegisterFreshDownloadLocalStatePrefs(PrefRegistrySimple* registry) {
  registry->RegisterStringPref(kWelcomedDownload, std::string());
}

std::string DownloadRecordForApp(const base::FilePath& app) {
#if BUILDFLAG(IS_MAC)
  // "flags;time;agent;event ID", e.g. "0083;6751a2b3;Safari;0F1E...".
  char buffer[1024];
  ssize_t size = getxattr(app.value().c_str(), "com.apple.quarantine", buffer,
                          sizeof(buffer), /*position=*/0, /*options=*/0);
  if (size <= 0) {
    return std::string();
  }
  std::string_view record(buffer, static_cast<size_t>(size));
  size_t flags_end = record.find(';');
  if (flags_end == std::string_view::npos) {
    return std::string(record);
  }
  return std::string(record.substr(flags_end + 1));
#else
  return std::string();
#endif
}

bool IsNewDownload(const std::string& record, PrefService* local_state) {
  if (record.empty() || record == local_state->GetString(kWelcomedDownload)) {
    return false;
  }
  local_state->SetString(kWelcomedDownload, record);
  return true;
}

bool IsFirstLaunchOfThisDownload(PrefService* local_state) {
#if BUILDFLAG(IS_MAC)
  return IsNewDownload(DownloadRecordForApp(base::apple::OuterBundlePath()),
                       local_state);
#else
  return false;
#endif
}

}  // namespace avora
