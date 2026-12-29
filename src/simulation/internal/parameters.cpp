// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/parameters.h"

#include <string>
#include <vector>

namespace chaos::simulation {

std::vector<ParameterDefinition> parameterDefinitions()
{
    const std::string version(parameterCatalogueVersion);
    return {
        ParameterDefinition{
            "av",
            ParameterType::Real,
            "dimensionless",
            NonNegativeFiniteReal{},
            ParameterScope::Simulation,
            version,
            0.0,
            0.0,
        },
        ParameterDefinition{
            "resolution",
            ParameterType::Integer,
            "spheres per simulation time unit",
            FiniteIntegerSet{{2, 5, 10}},
            ParameterScope::Simulation,
            version,
            2,
            1,
        },
        ParameterDefinition{
            "alternating_existence",
            ParameterType::Boolean,
            "dimensionless",
            BooleanDomain{},
            ParameterScope::Simulation,
            version,
            true,
            false,
        },
        ParameterDefinition{
            "visible_phase_duration",
            ParameterType::Real,
            "simulation time units",
            FiniteRealSet{{1.0}},
            ParameterScope::Simulation,
            version,
            1.0,
            1.0,
        },
        ParameterDefinition{
            "imperceptible_phase_duration",
            ParameterType::Real,
            "simulation time units",
            FiniteRealSet{{1.0}},
            ParameterScope::Simulation,
            version,
            1.0,
            1.0,
        },
        ParameterDefinition{
            "frame_handling",
            ParameterType::Choice,
            "mode",
            FiniteStringSet{{std::string("drop"), std::string("slowdown")}},
            ParameterScope::Pacing,
            version,
            std::string("drop"),
            std::string("drop"),
        },
        ParameterDefinition{
            "complementary_display",
            ParameterType::Boolean,
            "dimensionless",
            BooleanDomain{},
            ParameterScope::Observation,
            version,
            false,
            false,
        },
    };
}

} // namespace chaos::simulation
