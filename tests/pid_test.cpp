#include "seyir/pid.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

using seyir::Pid;
using seyir::PidConfig;

TEST(Pid, ProportionalTerm) {
    Pid pid({2.0, 0.0, 0.0, -100.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.update(3.0, 0.1), 6.0);
    EXPECT_DOUBLE_EQ(pid.update(-1.5, 0.1), -3.0);
}

TEST(Pid, IntegralTermAccumulatesOverTime) {
    Pid pid({0.0, 2.0, 0.0, -100.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.5), 1.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.5), 2.0);
    EXPECT_DOUBLE_EQ(pid.update(0.0, 0.5), 2.0);
}

TEST(Pid, DerivativeTermIsZeroOnFirstUpdate) {
    Pid pid({0.0, 0.0, 2.0, -100.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.update(5.0, 0.5), 0.0);
    EXPECT_DOUBLE_EQ(pid.update(6.0, 0.5), 4.0);
    EXPECT_DOUBLE_EQ(pid.update(6.0, 0.5), 0.0);
}

TEST(Pid, OutputIsClamped) {
    Pid pid({10.0, 0.0, 0.0, -1.0, 2.0});
    EXPECT_DOUBLE_EQ(pid.update(5.0, 0.1), 2.0);
    EXPECT_DOUBLE_EQ(pid.update(-5.0, 0.1), -1.0);
}

TEST(Pid, IntegralDoesNotGrowWhileSaturated) {
    for (const double sign : {1.0, -1.0}) {
        Pid pid({1.0, 1.0, 0.0, -1.0, 1.0});
        for (int i = 0; i < 1000; ++i) {
            EXPECT_DOUBLE_EQ(pid.update(sign * 10.0, 0.1), sign * 1.0);
        }
        // Birikme olsaydı çıkış uzun süre sınırda kalırdı.
        EXPECT_DOUBLE_EQ(pid.update(0.0, 0.1), 0.0);
    }
}

TEST(Pid, IntegralCanUnwindWhileSaturated) {
    for (const double sign : {1.0, -1.0}) {
        Pid pid({0.0, 1.0, 1.0, -1.0, 1.0});
        pid.update(sign * 0.9, 1.0);   // integral 0.9
        pid.update(sign * -2.0, 1.0);  // sınırda, integral donar
        // Türev çıkışı sınıra iter, hata ise integrali küçültür.
        EXPECT_DOUBLE_EQ(pid.update(sign * -0.5, 0.1), sign * 1.0);
        EXPECT_NEAR(pid.update(sign * -0.5, 0.1), sign * 0.80, 1e-12);
    }
}

TEST(Pid, ResetClearsState) {
    const PidConfig config{1.0, 1.0, 1.0, -100.0, 100.0};
    Pid used(config);
    used.update(4.0, 0.1);
    used.update(-7.0, 0.1);
    used.reset();
    Pid fresh(config);
    EXPECT_EQ(used.update(2.0, 0.1), fresh.update(2.0, 0.1));
    EXPECT_EQ(used.update(3.0, 0.1), fresh.update(3.0, 0.1));
}

TEST(Pid, RejectsInvalidInput) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(Pid({1.0, 0.0, 0.0, 1.0, 1.0}), std::invalid_argument);
    EXPECT_THROW(Pid({nan, 0.0, 0.0, -1.0, 1.0}), std::invalid_argument);
    Pid pid({1.0, 0.0, 0.0, -1.0, 1.0});
    EXPECT_THROW(pid.update(1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(pid.update(1.0, -0.1), std::invalid_argument);
    EXPECT_THROW(pid.update(nan, 0.1), std::invalid_argument);
}
