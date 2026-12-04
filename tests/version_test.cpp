#include <gtest/gtest.h>
#include "logbroker/version.hpp"

using namespace std::string_view_literals;   // put this inside the test, or at the top after the #includes

TEST(Version, ReturnsCorrectVersion) {
    EXPECT_EQ(logbroker::version(), "0.0.1"sv);
}

TEST(Version, IsNotEmpty) {
    EXPECT_FALSE(logbroker::version().empty());
}
