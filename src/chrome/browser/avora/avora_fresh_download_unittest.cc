// Copyright 2026 Avora. All rights reserved.

#include "chrome/browser/avora/avora_fresh_download.h"

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "build/build_config.h"
#include "components/prefs/testing_pref_service.h"
#include "testing/gtest/include/gtest/gtest.h"

#if BUILDFLAG(IS_MAC)
#include <sys/xattr.h>

#include <string>
#endif

namespace avora {
namespace {

class AvoraFreshDownloadTest : public testing::Test {
 protected:
  AvoraFreshDownloadTest() {
    RegisterFreshDownloadLocalStatePrefs(local_state_.registry());
  }

  TestingPrefServiceSimple local_state_;
};

TEST_F(AvoraFreshDownloadTest, EachDownloadIsNewOnce) {
  EXPECT_TRUE(IsNewDownload("6751a2b3;Safari;AAAA", &local_state_));
  EXPECT_FALSE(IsNewDownload("6751a2b3;Safari;AAAA", &local_state_));

  // Downloading it again is a new download.
  EXPECT_TRUE(IsNewDownload("6751c0de;Safari;BBBB", &local_state_));
  EXPECT_FALSE(IsNewDownload("6751c0de;Safari;BBBB", &local_state_));
}

TEST_F(AvoraFreshDownloadTest, NoRecordIsNeverNew) {
  // An update from Sparkle, or a local build.
  EXPECT_FALSE(IsNewDownload("", &local_state_));

  // And it doesn't forget the download it came after.
  EXPECT_TRUE(IsNewDownload("6751a2b3;Safari;AAAA", &local_state_));
  EXPECT_FALSE(IsNewDownload("", &local_state_));
  EXPECT_FALSE(IsNewDownload("6751a2b3;Safari;AAAA", &local_state_));
}

#if BUILDFLAG(IS_MAC)
class AvoraDownloadRecordTest : public testing::Test {
 protected:
  void SetUp() override {
    ASSERT_TRUE(dir_.CreateUniqueTempDir());
    app_ = dir_.GetPath().Append("Avora.app");
    ASSERT_TRUE(base::CreateDirectory(app_));
  }

  void Quarantine(const std::string& value) {
    ASSERT_EQ(0, setxattr(app_.value().c_str(), "com.apple.quarantine",
                          value.data(), value.size(), 0, 0));
  }

  base::ScopedTempDir dir_;
  base::FilePath app_;
};

TEST_F(AvoraDownloadRecordTest, UnquarantinedAppHasNoRecord) {
  EXPECT_EQ("", DownloadRecordForApp(app_));
}

TEST_F(AvoraDownloadRecordTest, RecordLeavesOutTheFlags) {
  Quarantine("0083;6751a2b3;Safari;0F1E2D3C-AAAA");
  EXPECT_EQ("6751a2b3;Safari;0F1E2D3C-AAAA", DownloadRecordForApp(app_));

  // Gatekeeper marks the app approved once it has opened; same download.
  Quarantine("00c3;6751a2b3;Safari;0F1E2D3C-AAAA");
  EXPECT_EQ("6751a2b3;Safari;0F1E2D3C-AAAA", DownloadRecordForApp(app_));
}

TEST_F(AvoraDownloadRecordTest, MissingAppHasNoRecord) {
  EXPECT_EQ("", DownloadRecordForApp(dir_.GetPath().Append("Gone.app")));
}
#endif  // BUILDFLAG(IS_MAC)

}  // namespace
}  // namespace avora
