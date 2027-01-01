// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "../../src/simulation/internal/geometry.h"
#include "../../src/simulation/internal/roles.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {

using chaos::simulation::Frame;
using chaos::simulation::ShellRole;
using chaos::simulation::SimulationGeometry;
using chaos::simulation::SourceRole;
using chaos::simulation::WaveGeometry;

constexpr Frame oracleFramesPerSecond = 60;
constexpr Frame oracleFinalFrame = 600;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "roles-test.cpp:" << line << ": check failed: " << expression << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)

const char *sourceRoleName(SourceRole role)
{
    return role == SourceRole::Chosen ? "Chosen" : "Paired";
}

const char *shellRoleName(ShellRole role)
{
    switch (role) {
    case ShellRole::Chosen:
        return "Chosen";
    case ShellRole::Paired:
        return "Paired";
    case ShellRole::Hidden:
        return "Hidden";
    }
    return "Unknown";
}

Frame clampFrame(Frame frame)
{
    if (frame < 0)
        return 0;
    if (frame > oracleFinalFrame)
        return oracleFinalFrame;
    return frame;
}

// Independent source oracle: walk the one-second impulse intervals instead of
// repeating the implementation's floor formula.
SourceRole oracleSourceRole(Frame frame, bool alternating)
{
    if (!alternating)
        return SourceRole::Chosen;
    const Frame bounded = clampFrame(frame);
    for (Frame impulse = 0; impulse <= oracleFinalFrame / oracleFramesPerSecond; ++impulse) {
        const Frame start = impulse * oracleFramesPerSecond;
        const Frame end = start + oracleFramesPerSecond;
        if (bounded >= start && bounded < end)
            return impulse % 2 == 0 ? SourceRole::Chosen : SourceRole::Paired;
    }
    return SourceRole::Chosen;
}

// Independent shell oracle: walk complete impulse sample groups to locate the
// impulse instead of repeating integer division and remainder.
ShellRole oracleShellRole(Frame emission, int resolution, bool alternating,
                          bool complementaryDisplay)
{
    if (!alternating)
        return ShellRole::Chosen;
    const int level = resolution >= 1 ? resolution : 1;
    Frame impulse = 0;
    while (Frame(level) * (impulse + 1) <= emission)
        ++impulse;
    const bool evenImpulse = impulse % 2 == 0;
    if (complementaryDisplay)
        return evenImpulse ? ShellRole::Chosen : ShellRole::Paired;
    const bool sharedBoundary = emission == Frame(level) * impulse;
    return (evenImpulse || sharedBoundary) ? ShellRole::Chosen : ShellRole::Hidden;
}

bool sameWave(const WaveGeometry &left, const WaveGeometry &right)
{
    return left.emission == right.emission && left.centerX == right.centerX &&
           left.radius == right.radius && left.resolution == right.resolution &&
           left.emissionTime == right.emissionTime;
}

bool sameGeometry(const SimulationGeometry &left, const SimulationGeometry &right)
{
    if (left.sourceX != right.sourceX || left.waves.size() != right.waves.size())
        return false;
    for (std::size_t i = 0; i < left.waves.size(); ++i) {
        if (!sameWave(left.waves[i], right.waves[i]))
            return false;
    }
    return true;
}

void checkSource(Frame frame, bool alternating)
{
    const SourceRole expected = oracleSourceRole(frame, alternating);
    const SourceRole actual = chaos::simulation::sourceRole(frame, alternating);
    if (actual != expected) {
        std::cerr << "sourceRole frame=" << frame << " alternating=" << alternating
                  << " actual=" << sourceRoleName(actual) << " expected=" << sourceRoleName(expected)
                  << '\n';
    }
    EXPECT(actual == expected);
}

struct RoleCounts
{
    int chosen = 0;
    int paired = 0;
    int hidden = 0;
};

RoleCounts countRoles(const std::vector<ShellRole> &roles)
{
    RoleCounts counts;
    for (ShellRole role : roles) {
        switch (role) {
        case ShellRole::Chosen:
            ++counts.chosen;
            break;
        case ShellRole::Paired:
            ++counts.paired;
            break;
        case ShellRole::Hidden:
            ++counts.hidden;
            break;
        }
    }
    return counts;
}

} // namespace

int main()
{
    const std::vector<double> avValues{0.0, 0.5, 1.0, 2.0, 7.25};
    const std::vector<int> resolutions{1, 2, 5, 10};

    // Full matrix: every frame 0..600, AV, resolution, and both flags varied
    // independently. Source roles are checked once per frame and flag pair.
    for (Frame frame = 0; frame <= oracleFinalFrame; ++frame) {
        for (bool alternating : {false, true})
            checkSource(frame, alternating);

        for (int resolution : resolutions) {
            for (bool alternating : {false, true}) {
                for (bool complementaryDisplay : {false, true}) {
                    std::vector<ShellRole> referenceRoles;
                    bool haveReference = false;
                    for (double av : avValues) {
                        const auto geometry =
                            chaos::simulation::simulationGeometry(frame, av, resolution);
                        const auto roles = chaos::simulation::shellRoles(
                            geometry, alternating, complementaryDisplay);
                        if (!haveReference) {
                            referenceRoles = roles;
                            haveReference = true;
                        } else {
                            if (roles != referenceRoles) {
                                std::cerr << "shellRoles AV-independent frame=" << frame
                                          << " N=" << resolution << " av=" << av
                                          << " alternating=" << alternating
                                          << " display=" << complementaryDisplay << '\n';
                            }
                            EXPECT(roles == referenceRoles);
                        }
                        if (roles.size() != geometry.waves.size()) {
                            std::cerr << "shellRoles frame=" << frame << " N=" << resolution
                                      << " av=" << av
                                      << " alternating=" << alternating
                                      << " display=" << complementaryDisplay
                                      << " size=" << roles.size()
                                      << " expected=" << geometry.waves.size() << '\n';
                        }
                        EXPECT(roles.size() == geometry.waves.size());

                        for (std::size_t i = 0; i < geometry.waves.size(); ++i) {
                            const WaveGeometry &wave = geometry.waves[i];
                            const ShellRole expected = oracleShellRole(
                                wave.emission, wave.resolution, alternating,
                                complementaryDisplay);
                            if (i < roles.size() && roles[i] != expected) {
                                std::cerr << "shellRoles frame=" << frame
                                          << " N=" << resolution << " av=" << av
                                          << " index=" << i << " emission=" << wave.emission
                                          << " alternating=" << alternating
                                          << " display=" << complementaryDisplay
                                          << " actual=" << shellRoleName(roles[i])
                                          << " expected=" << shellRoleName(expected) << '\n';
                            }
                            EXPECT(i < roles.size() && roles[i] == expected);
                            EXPECT(chaos::simulation::shellRole(
                                       wave, alternating, complementaryDisplay) == expected);
                        }
                    }
                }
            }
        }
    }

    // Explicit source boundaries and frame clamping, including the full Frame range.
    struct SourceCase
    {
        Frame frame;
        SourceRole role;
    };
    const std::vector<SourceCase> sourceCases{
        {0, SourceRole::Chosen},       {1, SourceRole::Chosen},
        {59, SourceRole::Chosen},      {60, SourceRole::Paired},
        {61, SourceRole::Paired},      {119, SourceRole::Paired},
        {120, SourceRole::Chosen},     {179, SourceRole::Chosen},
        {180, SourceRole::Paired},     {599, SourceRole::Paired},
        {600, SourceRole::Chosen},     {-1, SourceRole::Chosen},
        {-60, SourceRole::Chosen},     {-180, SourceRole::Chosen},
        {-1000, SourceRole::Chosen},   {601, SourceRole::Chosen},
        {700, SourceRole::Chosen},     {std::numeric_limits<Frame>::min(), SourceRole::Chosen},
        {std::numeric_limits<Frame>::max(), SourceRole::Chosen}};
    for (const auto &c : sourceCases) {
        const SourceRole actual = chaos::simulation::sourceRole(c.frame, true);
        if (actual != c.role) {
            std::cerr << "source boundary frame=" << c.frame << " actual="
                      << sourceRoleName(actual) << " expected=" << sourceRoleName(c.role) << '\n';
        }
        EXPECT(actual == c.role);
        EXPECT(chaos::simulation::sourceRole(c.frame, false) == SourceRole::Chosen);
    }

    // Resolution fallback below baseline matches N = 1 in shellRole and shellRoles.
    for (int invalid : {0, -1, -25}) {
        for (bool alternating : {false, true}) {
            for (bool complementaryDisplay : {false, true}) {
                for (Frame emission = 0; emission < 12; ++emission) {
                    const WaveGeometry fallback{emission, 0.0, 1.0, invalid, 0.0};
                    const WaveGeometry baseline{emission, 0.0, 1.0, 1, 0.0};
                    const ShellRole fallbackRole = chaos::simulation::shellRole(
                        fallback, alternating, complementaryDisplay);
                    const ShellRole baselineRole = chaos::simulation::shellRole(
                        baseline, alternating, complementaryDisplay);
                    const ShellRole expected = oracleShellRole(
                        emission, 1, alternating, complementaryDisplay);
                    EXPECT(fallbackRole == baselineRole);
                    EXPECT(fallbackRole == expected);
                }
            }
        }

        const auto fallbackGeometry = chaos::simulation::simulationGeometry(600, 0.5, invalid);
        const auto baselineGeometry = chaos::simulation::simulationGeometry(600, 0.5, 1);
        EXPECT(fallbackGeometry.waves.size() == baselineGeometry.waves.size());
        for (bool alternating : {false, true}) {
            for (bool complementaryDisplay : {false, true}) {
                EXPECT(chaos::simulation::shellRoles(fallbackGeometry, alternating,
                                                     complementaryDisplay) ==
                       chaos::simulation::shellRoles(baselineGeometry, alternating,
                                                     complementaryDisplay));
            }
        }
    }

    // Independent endpoint counts at frame 600 from the architecture table.
    struct EndpointCase
    {
        int resolution;
        int emitted;
        int chosenWithoutDisplay;
        int hiddenWithoutDisplay;
        int chosenBoth;
        int pairedBoth;
    };
    const std::array<EndpointCase, 4> endpointCases{{
        {1, 10, 10, 0, 5, 5},
        {2, 20, 15, 5, 10, 10},
        {5, 50, 30, 20, 25, 25},
        {10, 100, 55, 45, 50, 50},
    }};
    for (const auto &endpoint : endpointCases) {
        std::array<std::vector<ShellRole>, 2> referenceContinuous;
        std::vector<ShellRole> referenceWithoutDisplay;
        std::vector<ShellRole> referenceWithDisplay;
        bool haveReference = false;
        for (double av : avValues) {
            const auto geometry =
                chaos::simulation::simulationGeometry(600, av, endpoint.resolution);
            const SimulationGeometry snapshot = geometry;
            EXPECT(geometry.waves.size() == static_cast<std::size_t>(endpoint.emitted));
            const bool firstAv = !haveReference;

            for (bool complementaryDisplay : {false, true}) {
                const auto continuous =
                    chaos::simulation::shellRoles(geometry, false, complementaryDisplay);
                const RoleCounts counts = countRoles(continuous);
                EXPECT(counts.chosen == endpoint.emitted);
                EXPECT(counts.paired == 0);
                EXPECT(counts.hidden == 0);
                const std::size_t flagIndex = complementaryDisplay ? 1 : 0;
                if (firstAv)
                    referenceContinuous[flagIndex] = continuous;
                else
                    EXPECT(continuous == referenceContinuous[flagIndex]);
            }

            const auto withoutDisplay = chaos::simulation::shellRoles(geometry, true, false);
            const RoleCounts withoutCounts = countRoles(withoutDisplay);
            EXPECT(withoutCounts.chosen == endpoint.chosenWithoutDisplay);
            EXPECT(withoutCounts.paired == 0);
            EXPECT(withoutCounts.hidden == endpoint.hiddenWithoutDisplay);

            const auto withDisplay = chaos::simulation::shellRoles(geometry, true, true);
            const RoleCounts withCounts = countRoles(withDisplay);
            EXPECT(withCounts.chosen == endpoint.chosenBoth);
            EXPECT(withCounts.paired == endpoint.pairedBoth);
            EXPECT(withCounts.hidden == 0);

            if (firstAv) {
                referenceWithoutDisplay = withoutDisplay;
                referenceWithDisplay = withDisplay;
                haveReference = true;
            } else {
                EXPECT(withoutDisplay == referenceWithoutDisplay);
                EXPECT(withDisplay == referenceWithDisplay);
            }
            EXPECT(sameGeometry(geometry, snapshot));
        }

        // A same-frame AV edit from 0.5 to 7.25 keeps every endpoint role and
        // classification leaves both geometries unchanged.
        const auto beforeEdit =
            chaos::simulation::simulationGeometry(600, 0.5, endpoint.resolution);
        const auto afterEdit =
            chaos::simulation::simulationGeometry(600, 7.25, endpoint.resolution);
        const SimulationGeometry beforeSnapshot = beforeEdit;
        const SimulationGeometry afterSnapshot = afterEdit;
        EXPECT(chaos::simulation::shellRoles(beforeEdit, true, false) ==
               chaos::simulation::shellRoles(afterEdit, true, false));
        EXPECT(chaos::simulation::shellRoles(beforeEdit, true, true) ==
               chaos::simulation::shellRoles(afterEdit, true, true));
        EXPECT(chaos::simulation::shellRoles(beforeEdit, false, false) ==
               chaos::simulation::shellRoles(afterEdit, false, false));
        EXPECT(sameGeometry(beforeEdit, beforeSnapshot));
        EXPECT(sameGeometry(afterEdit, afterSnapshot));
    }

    // Golden N = 2 prefix around shared boundaries.
    const auto heldTwo = chaos::simulation::simulationGeometry(600, 0.5, 2);
    const std::array<ShellRole, 6> bothFlagsOn{
        ShellRole::Chosen, ShellRole::Chosen, ShellRole::Paired,
        ShellRole::Paired, ShellRole::Chosen, ShellRole::Chosen};
    const std::array<ShellRole, 6> displayOff{
        ShellRole::Chosen, ShellRole::Chosen, ShellRole::Chosen,
        ShellRole::Hidden, ShellRole::Chosen, ShellRole::Chosen};
    const auto heldBoth = chaos::simulation::shellRoles(heldTwo, true, true);
    const auto heldDisplayOff = chaos::simulation::shellRoles(heldTwo, true, false);
    EXPECT(heldBoth.size() >= bothFlagsOn.size());
    EXPECT(heldDisplayOff.size() >= displayOff.size());
    for (std::size_t i = 0; i < bothFlagsOn.size() && i < heldBoth.size(); ++i)
        EXPECT(heldBoth[i] == bothFlagsOn[i]);
    for (std::size_t i = 0; i < displayOff.size() && i < heldDisplayOff.size(); ++i)
        EXPECT(heldDisplayOff[i] == displayOff[i]);

    // Ordering and no-mutation: shellRoles preserves geometry order and both
    // classification entry points leave the wave and geometry untouched. The
    // fixture mixes Chosen, Paired and Hidden roles across both display flags.
    SimulationGeometry custom;
    custom.sourceX = 3.25;
    custom.waves = {
        WaveGeometry{5, 1.25, 2.0, 2, 2.5},
        WaveGeometry{0, 0.0, 3.25, 1, 0.0},
        WaveGeometry{7, 0.75, 2.5, 5, 1.4},
        WaveGeometry{1, 0.5, 2.75, 0, 1.0},
        WaveGeometry{10, 2.0, 1.25, 10, 1.0},
        WaveGeometry{12, 2.4, 0.85, 10, 1.2},
    };
    const SimulationGeometry customSnapshot = custom;
    const std::array<ShellRole, 6> customWithDisplay{
        ShellRole::Chosen, ShellRole::Chosen, ShellRole::Paired,
        ShellRole::Paired, ShellRole::Paired, ShellRole::Paired};
    const std::array<ShellRole, 6> customWithoutDisplay{
        ShellRole::Chosen, ShellRole::Chosen, ShellRole::Hidden,
        ShellRole::Chosen, ShellRole::Chosen, ShellRole::Hidden};
    const auto customWithRoles = chaos::simulation::shellRoles(custom, true, true);
    const auto customWithoutRoles = chaos::simulation::shellRoles(custom, true, false);
    EXPECT(customWithRoles.size() == customWithDisplay.size());
    EXPECT(customWithoutRoles.size() == customWithoutDisplay.size());
    for (std::size_t i = 0; i < customWithDisplay.size() && i < customWithRoles.size(); ++i)
        EXPECT(customWithRoles[i] == customWithDisplay[i]);
    for (std::size_t i = 0;
         i < customWithoutDisplay.size() && i < customWithoutRoles.size(); ++i)
        EXPECT(customWithoutRoles[i] == customWithoutDisplay[i]);
    EXPECT(sameGeometry(custom, customSnapshot));
    for (bool alternating : {false, true}) {
        for (bool complementaryDisplay : {false, true}) {
            const auto roles =
                chaos::simulation::shellRoles(custom, alternating, complementaryDisplay);
            EXPECT(roles.size() == custom.waves.size());
            EXPECT(sameGeometry(custom, customSnapshot));
            for (std::size_t i = 0; i < custom.waves.size(); ++i) {
                const WaveGeometry waveSnapshot = custom.waves[i];
                const ShellRole expected = oracleShellRole(
                    custom.waves[i].emission, custom.waves[i].resolution, alternating,
                    complementaryDisplay);
                EXPECT(i < roles.size() && roles[i] == expected);
                EXPECT(chaos::simulation::shellRole(custom.waves[i], alternating,
                                                    complementaryDisplay) == expected);
                EXPECT(sameWave(custom.waves[i], waveSnapshot));
            }
            EXPECT(sameGeometry(custom, customSnapshot));
        }
    }

    // Representative matrix geometries also compare unchanged after classification.
    for (Frame frame : {Frame(0), Frame(60), Frame(61), Frame(600)}) {
        for (int resolution : resolutions) {
            const auto geometry =
                chaos::simulation::simulationGeometry(frame, 0.5, resolution);
            const SimulationGeometry snapshot = geometry;
            for (bool alternating : {false, true}) {
                for (bool complementaryDisplay : {false, true}) {
                    chaos::simulation::shellRoles(geometry, alternating, complementaryDisplay);
                    for (const WaveGeometry &wave : geometry.waves)
                        chaos::simulation::shellRole(wave, alternating, complementaryDisplay);
                    EXPECT(sameGeometry(geometry, snapshot));
                }
            }
            EXPECT(sameGeometry(geometry, snapshot));
        }
    }

    if (failures != 0) {
        std::cerr << failures << " role check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "roles-test: all checks passed\n";
    return EXIT_SUCCESS;
}
