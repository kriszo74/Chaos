// Negative policy reader: Camera must not be reachable through the public facade.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"

int main()
{
    chaos::interaction::Camera camera;
    return camera.log2Zoom == 0.0 ? 0 : 1;
}
