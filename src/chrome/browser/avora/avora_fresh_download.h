// Copyright 2026 Avora. All rights reserved.

#ifndef CHROME_BROWSER_AVORA_AVORA_FRESH_DOWNLOAD_H_
#define CHROME_BROWSER_AVORA_AVORA_FRESH_DOWNLOAD_H_

#include <string>

class PrefRegistrySimple;
class PrefService;

namespace base {
class FilePath;
}

namespace avora {

// Tells a copy of Avora that has just been downloaded apart from one that has
// been running all along, so that downloading Avora again (after deleting the
// app, say) still opens the welcome tour even though the profile already had
// its first run.
//
// macOS tags a download with a quarantine record naming that download, and a
// copy dragged out of the DMG carries the DMG's record.  Sparkle's updates
// aren't tagged, and nor is a build from out/Default, so neither counts.

void RegisterFreshDownloadLocalStatePrefs(PrefRegistrySimple* registry);

// True the first time this copy of Avora runs after being downloaded.  Records
// the download in |local_state|, so it's true once per download.  Reads the
// app bundle's attributes, so call it where blocking is allowed.
bool IsFirstLaunchOfThisDownload(PrefService* local_state);

// The parts of IsFirstLaunchOfThisDownload(), for tests.

// The download |app| came from, from its quarantine record, or empty when it
// has none.  The record's flags change once Gatekeeper has let the app open,
// so they're left out; the rest (time, downloading app, event ID) names the
// download.
std::string DownloadRecordForApp(const base::FilePath& app);

// True when |record| is a download not seen before, which it then remembers.
bool IsNewDownload(const std::string& record, PrefService* local_state);

}  // namespace avora

#endif  // CHROME_BROWSER_AVORA_AVORA_FRESH_DOWNLOAD_H_
