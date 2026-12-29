// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/roles.h"

#include <algorithm>

namespace chaos::simulation {

SourceRole sourceRole(Frame frame, bool alternatingEnabled)
{
    if (!alternatingEnabled)
        return SourceRole::Chosen;
    const Frame bounded = std::clamp<Frame>(frame, 0, finalFrame);
    const Frame impulse = bounded / framesPerSecond;
    return impulse % 2 == 0 ? SourceRole::Chosen : SourceRole::Paired;
}

ShellRole shellRole(const WaveGeometry &wave, bool alternatingEnabled,
                    bool complementaryDisplayEnabled)
{
    if (!alternatingEnabled)
        return ShellRole::Chosen;
    const int level = wave.resolution >= 1 ? wave.resolution : 1;
    const Frame impulse = wave.emission / level;
    const bool evenImpulse = impulse % 2 == 0;
    if (complementaryDisplayEnabled)
        return evenImpulse ? ShellRole::Chosen : ShellRole::Paired;
    const bool sharedBoundary = wave.emission % level == 0;
    return evenImpulse || sharedBoundary ? ShellRole::Chosen : ShellRole::Hidden;
}

std::vector<ShellRole> shellRoles(const SimulationGeometry &geometry, bool alternatingEnabled,
                                  bool complementaryDisplayEnabled)
{
    std::vector<ShellRole> roles;
    roles.reserve(geometry.waves.size());
    for (const WaveGeometry &wave : geometry.waves)
        roles.push_back(shellRole(wave, alternatingEnabled, complementaryDisplayEnabled));
    return roles;
}

} // namespace chaos::simulation
