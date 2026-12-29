// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace chaos::simulation {

// Version of the authoritative simulation parameter catalogue.
inline constexpr std::string_view parameterCatalogueVersion = "1";

enum class ParameterType { Real, Integer, Boolean, Choice };

// Parameter ownership: simulation model inputs, pacing mode, or observation
// display settings.
enum class ParameterScope { Simulation, Pacing, Observation };

// Domain alternatives. Each matches exactly one ParameterType alternative.
struct FiniteRealSet
{
    std::vector<double> values;
};

struct NonNegativeFiniteReal
{
};

struct FiniteIntegerSet
{
    std::vector<int> values;
};

struct BooleanDomain
{
};

struct FiniteStringSet
{
    std::vector<std::string> values;
};

inline bool operator==(const FiniteRealSet &left, const FiniteRealSet &right)
{
    return left.values == right.values;
}

inline bool operator!=(const FiniteRealSet &left, const FiniteRealSet &right)
{
    return !(left == right);
}

inline bool operator==(const NonNegativeFiniteReal &, const NonNegativeFiniteReal &)
{
    return true;
}

inline bool operator!=(const NonNegativeFiniteReal &, const NonNegativeFiniteReal &)
{
    return false;
}

inline bool operator==(const FiniteIntegerSet &left, const FiniteIntegerSet &right)
{
    return left.values == right.values;
}

inline bool operator!=(const FiniteIntegerSet &left, const FiniteIntegerSet &right)
{
    return !(left == right);
}

inline bool operator==(const BooleanDomain &, const BooleanDomain &)
{
    return true;
}

inline bool operator!=(const BooleanDomain &, const BooleanDomain &)
{
    return false;
}

inline bool operator==(const FiniteStringSet &left, const FiniteStringSet &right)
{
    return left.values == right.values;
}

inline bool operator!=(const FiniteStringSet &left, const FiniteStringSet &right)
{
    return !(left == right);
}

using ParameterValue = std::variant<double, int, bool, std::string>;

using ParameterDomain = std::variant<FiniteRealSet, NonNegativeFiniteReal, FiniteIntegerSet,
                                     BooleanDomain, FiniteStringSet>;

// Authoritative metadata for one preset-eligible parameter. Values are typed
// and the declared type matches the active domain alternative. Shipped values
// reflect the shipped startup configuration; fallbacks are the effective values
// used when a setting is missing or invalid. Resolution keeps offered domain
// {2,5,10}; startup decoding rejects an explicit 1 and falls back to 1, creation
// validation accepts 1, and runtime SetResolution rejects 1. Duration fallbacks
// remain 1 while an invalid duration disables alternation through the decoder.
struct ParameterDefinition
{
    std::string key;
    ParameterType type = ParameterType::Real;
    std::string unit;
    ParameterDomain domain;
    ParameterScope scope = ParameterScope::Simulation;
    std::string catalogueVersion;
    ParameterValue shippedValue;
    ParameterValue fallbackValue;
};

// Returns the seven authoritative definitions in stable order: av, resolution,
// alternating_existence, visible_phase_duration, imperceptible_phase_duration,
// frame_handling, complementary_display. Metadata-only query: performs no I/O
// and adds no decoding, validation or other policy. Labels and search belong to
// Tools; GUI display configuration and run state are not part of this
// catalogue.
std::vector<ParameterDefinition> parameterDefinitions();

} // namespace chaos::simulation
