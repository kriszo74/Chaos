// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "colors.h"

#include <algorithm>

namespace Colors
{
const std::array<PaletteEntry, paletteSize> &palette()
{
    static const std::array<PaletteEntry, paletteSize> entries{{
        {QStringLiteral("Turquoise"), QStringLiteral("#40E0D0"), QColor(0x40, 0xE0, 0xD0)},
        {QStringLiteral("Sky blue"), QStringLiteral("#17C4FE"), QColor(0x17, 0xC4, 0xFE)},
        {QStringLiteral("Azure"), QStringLiteral("#1D8DFF"), QColor(0x1D, 0x8D, 0xFF)},
        {QStringLiteral("Violet"), QStringLiteral("#BD62FE"), QColor(0xBD, 0x62, 0xFE)},
        {QStringLiteral("Rose"), QStringLiteral("#F852B4"), QColor(0xF8, 0x52, 0xB4)},
        {QStringLiteral("Coral"), QStringLiteral("#FF5263"), QColor(0xFF, 0x52, 0x63)},
        {QStringLiteral("Orange"), QStringLiteral("#FF6C05"), QColor(0xFF, 0x6C, 0x05)},
        {QStringLiteral("Amber"), QStringLiteral("#E8C122"), QColor(0xE8, 0xC1, 0x22)},
        {QStringLiteral("Lime"), QStringLiteral("#C5F716"), QColor(0xC5, 0xF7, 0x16)},
        {QStringLiteral("Mint"), QStringLiteral("#39EF90"), QColor(0x39, 0xEF, 0x90)},
    }};
    return entries;
}

int normalizeIndex(int index)
{
    return index >= 0 && index < paletteSize ? index : defaultIndex;
}

int complementaryIndex(int index)
{
    return (normalizeIndex(index) + paletteSize / 2) % paletteSize;
}

const PaletteEntry &entry(int index)
{
    return palette()[static_cast<std::size_t>(normalizeIndex(index))];
}

QColor chosenColor(int index)
{
    return entry(index).color;
}

QColor complementaryColor(int index)
{
    return palette()[static_cast<std::size_t>(complementaryIndex(index))].color;
}

QString chosenName(int index)
{
    return entry(index).name;
}

QString complementaryName(int index)
{
    return palette()[static_cast<std::size_t>(complementaryIndex(index))].name;
}
} // namespace Colors
