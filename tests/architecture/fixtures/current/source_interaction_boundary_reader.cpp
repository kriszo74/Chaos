// Live L1 Source Interaction boundary reader: a real linked CMake consumer
// that includes only chaos/source_interaction/boundary.h, is built through the
// chaos-source-interaction target usage requirements, and verifies that the
// header compiles and the public namespace is available under only the
// target's usage root, without any other Chaos module or Qt.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/source_interaction/boundary.h"

namespace source_interaction_boundary = chaos::source_interaction;

int main()
{
    using namespace source_interaction_boundary;
    return 0;
}
