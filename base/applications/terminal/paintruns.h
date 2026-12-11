/*
 * PROJECT:     LiberNT Terminal
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Split a terminal line into paint runs
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#pragma once

#include "vt.h"

struct ColumnRange
{
    int First;
    int End;

    bool Overlaps(int first, int end) const
    {
        return First < End && First < end && first < End;
    }
};

enum class MatchHighlight
{
    None,
    Match,
    Current
};

struct MatchColumns
{
    ColumnRange Columns;
    MatchHighlight Highlight;
};

struct PaintRun
{
    ColumnRange Columns;
    bool Selected;
    MatchHighlight Match;
};

std::vector<PaintRun> BuildPaintRuns(const Vt::Line &line, ColumnRange selection,
                                    const std::vector<MatchColumns> &matches);
