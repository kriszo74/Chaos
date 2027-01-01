// Live direct-consumer probe: the approved Simulation public boundary exposes
// classify through simulation.h and returns the expected source and ordered
// shell roles for the supplied snapshot.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/simulation.h"

#include <vector>

int main()
{
    chaos::simulation::Snapshot snapshot;
    snapshot.frame = 60;
    snapshot.alternating = true;
    snapshot.waves.push_back(chaos::simulation::WaveGeometry{1, 0.5, 0.5, 2, 0.5});
    snapshot.waves.push_back(chaos::simulation::WaveGeometry{3, 0.75, 0.25, 2, 1.5});

    const chaos::simulation::Classification withoutComplement =
        chaos::simulation::classify(snapshot, false);
    if (withoutComplement.source != chaos::simulation::SourceRole::Paired)
        return 1;
    const std::vector<chaos::simulation::ShellRole> expectedWithout{
        chaos::simulation::ShellRole::Chosen,
        chaos::simulation::ShellRole::Hidden,
    };
    if (withoutComplement.shells != expectedWithout)
        return 2;

    const chaos::simulation::Classification withComplement =
        chaos::simulation::classify(snapshot, true);
    if (withComplement.source != chaos::simulation::SourceRole::Paired)
        return 3;
    const std::vector<chaos::simulation::ShellRole> expectedWith{
        chaos::simulation::ShellRole::Chosen,
        chaos::simulation::ShellRole::Paired,
    };
    if (withComplement.shells != expectedWith)
        return 4;
    return 0;
}
