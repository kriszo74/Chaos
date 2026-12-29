// Negative policy reader: the Simulation operation name must not be exposed under Interaction.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"

int main()
{
    chaos::interaction::Simulation *simulation = nullptr;
    return simulation == nullptr ? 0 : 1;
}
