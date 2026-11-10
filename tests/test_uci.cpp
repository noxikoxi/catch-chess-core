#include <gtest/gtest.h>
#include "uci.h"

TEST(TimeBudget, NeverPlansPastHalfTheClock) {
    // 1 s left, +2 s increment: the old formula gave 25 + 1400 = 1425 ms
    EXPECT_EQ(time_budget(1000, 2000, 0, 0), 500);
    EXPECT_EQ(time_budget(1000, 2000, 0, 50), 450);
}

TEST(TimeBudget, NormalClockIsUnchangedApartFromOverhead) {
    // 3+2 blitz at the start: 180000 / 40 + 0.7 * 2000
    EXPECT_EQ(time_budget(180000, 2000, 0, 0), 5900);
    EXPECT_EQ(time_budget(180000, 2000, 0, 50), 5850);
    EXPECT_EQ(time_budget(60000, 0, 19, 50), 2950);
}

TEST(TimeBudget, KeepsAMinimumWhenAlmostOutOfTime) {
    EXPECT_EQ(time_budget(40, 0, 0, 50), 10);
}
