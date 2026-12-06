/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     See COPYING in the top-level directory
 * PURPOSE:     Cover secure narrow uppercase conversion validation
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include "secure_string_case.h"

START_TEST(strupr_s)
{
    RunNarrowCases(_strupr_s, "41424330392d2100", "80e9414243005555");
}
