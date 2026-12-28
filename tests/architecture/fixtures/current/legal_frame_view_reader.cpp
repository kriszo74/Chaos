// Legal current-repository FrameView reader: reads the coherent value through
// the Interaction header without requiring the future P3 isolated facade.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "interaction/session.h"

int main()
{
    chaos::interaction::FrameView view;
    return view.snapshot.frame == 0 ? 0 : 1;
}
