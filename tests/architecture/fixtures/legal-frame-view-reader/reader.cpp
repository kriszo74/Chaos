// Legal isolated FrameView reader: includes only the Interaction facade.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/interaction/session.h"

int main()
{
    chaos::interaction::FrameView view;
    return view.snapshot.frame == 0 ? 0 : 1;
}
