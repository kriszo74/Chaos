// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "simulation/geometry.h"

#include <vector>

namespace chaos::simulation {

// Semantic role of the source for a simulation frame.
enum class SourceRole { Chosen, Paired };

// Semantic display role of one emitted shell.
enum class ShellRole { Chosen, Paired, Hidden };

// Classifies the source phase at the given frame without mutating any state.
// With alternating existence disabled the source is always Chosen. With
// alternation enabled the frame is clamped to [0, finalFrame] and the role is
// Chosen when floor(clampedFrame / framesPerSecond) is even, Paired when odd.
SourceRole sourceRole(Frame frame, bool alternatingEnabled);

// Classifies one emitted shell without mutating the wave.
// Requires wave.emission >= 0 (geometry emits only non-negative emission
// indices); over this domain integer division is floor division. With
// alternation disabled every shell is Chosen. With alternation enabled the
// effective resolution falls back to 1 when below baseline and
// `impulse = floor(wave.emission / effectiveResolution)`:
// - complementary display enabled: Chosen for even impulses, Paired for odd;
//   shared integer boundaries belong to the starting impulse.
// - complementary display disabled: Chosen for even impulses or shared integer
//   boundaries (wave.emission % effectiveResolution == 0), otherwise Hidden.
ShellRole shellRole(const WaveGeometry &wave, bool alternatingEnabled,
                    bool complementaryDisplayEnabled);

// Classifies every shell in emission order without mutating geometry.
// The result has one role per geometry.waves entry in the same order; each role
// is classified by shellRole, whose non-negative emission precondition applies.
std::vector<ShellRole> shellRoles(const SimulationGeometry &geometry, bool alternatingEnabled,
                                  bool complementaryDisplayEnabled);

} // namespace chaos::simulation
