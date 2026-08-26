#include "window_style_policy.h"

#include <gtest/gtest.h>

namespace air_window_control {

TEST(WindowStylePolicy, ClickThroughOwnsOnlyTransparentStyle) {
  const LONG_PTR enabled =
      ComposeManagedExtendedStyle(0, true, false, false);
  EXPECT_NE(enabled & WS_EX_TRANSPARENT, 0);
  EXPECT_NE(enabled & WS_EX_LAYERED, 0);

  const LONG_PTR disabled =
      ComposeManagedExtendedStyle(enabled, false, true, false);
  EXPECT_EQ(disabled & WS_EX_TRANSPARENT, 0);
  EXPECT_NE(disabled & WS_EX_LAYERED, 0);
}

TEST(WindowStylePolicy, CaptureProtectionDoesNotBreakClickThrough) {
  const LONG_PTR capture_enabled =
      ComposeManagedExtendedStyle(0, true, true, false);
  const LONG_PTR capture_disabled =
      ComposeManagedExtendedStyle(capture_enabled, true, false, false);
  EXPECT_NE(capture_disabled & WS_EX_TRANSPARENT, 0);
  EXPECT_NE(capture_disabled & WS_EX_LAYERED, 0);
}

TEST(WindowStylePolicy, RestoresOriginalLayeredStateWhenBothFeaturesStop) {
  const LONG_PTR without_original_layer =
      ComposeManagedExtendedStyle(WS_EX_LAYERED, false, false, false);
  EXPECT_EQ(without_original_layer & WS_EX_LAYERED, 0);

  const LONG_PTR with_original_layer =
      ComposeManagedExtendedStyle(0, false, false, true);
  EXPECT_NE(with_original_layer & WS_EX_LAYERED, 0);
}

}  // namespace air_window_control
