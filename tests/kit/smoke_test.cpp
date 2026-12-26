#include <gtest/gtest.h>

#include "kit/kit_probe.h"

namespace ai2048::kit {

TEST(KitProbeTest, NameIsStable) { EXPECT_EQ(ProbeName(), "kit-probe"); }

}  // namespace ai2048::kit
