// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include <QColor>
#include <QString>

#include <array>

namespace Colors
{
constexpr int paletteSize = 10;
constexpr int defaultIndex = 0;

struct PaletteEntry
{
    QString name;
    QString hex;
    QColor color;
};

const std::array<PaletteEntry, paletteSize> &palette();
int normalizeIndex(int index);
int complementaryIndex(int index);
const PaletteEntry &entry(int index);
QColor chosenColor(int index);
QColor complementaryColor(int index);
QString chosenName(int index);
QString complementaryName(int index);
} // namespace Colors
