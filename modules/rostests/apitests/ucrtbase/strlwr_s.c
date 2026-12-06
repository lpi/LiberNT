/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     See COPYING in the top-level directory
 * PURPOSE:     Cover secure narrow lowercase conversion validation
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include "secure_string_case.h"

START_TEST(strlwr_s)
{
    RunNarrowCases(_strlwr_s, "61626330392d2100", "80e9616263005555");
}
