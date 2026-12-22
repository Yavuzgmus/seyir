#include "seyir/version.hpp"

#include <gtest/gtest.h>

TEST(Version, MatchesProjectVersion) {
    EXPECT_EQ(seyir::version(), SEYIR_EXPECTED_VERSION);
}
