/*
 * PROJECT:     LiberNT Terminal
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Split a terminal line into paint runs
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include "paintruns.h"

std::vector<PaintRun>
BuildPaintRuns(const Vt::Line &line, ColumnRange selection, const std::vector<MatchColumns> &matches)
{
    std::vector<PaintRun> runs;
    int columns = (int)line.Cells.size();
    for (int first = 0; first < columns;)
    {
        int end = first + line.CellSpan(first);
        bool selected = selection.Overlaps(first, end);
        MatchHighlight match = MatchHighlight::None;
        for (const MatchColumns &range : matches)
        {
            if (range.Columns.Overlaps(first, end) && range.Highlight > match)
                match = range.Highlight;
        }

        if (!runs.empty() && runs.back().Selected == selected && runs.back().Match == match &&
            line.Cells[runs.back().Columns.First].Attr == line.Cells[first].Attr)
        {
            runs.back().Columns.End = end;
        }
        else
        {
            runs.push_back({ { first, end }, selected, match });
        }
        first = end;
    }
    return runs;
}
