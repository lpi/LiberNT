/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     ADO connection activation and properties
 * COPYRIGHT:   Copyright 2026 LiberNT
 */

#define STANDALONE
#include <apitest.h>

extern void func_Connection(void);
extern void func_TransactionProperties(void);
extern void func_Parameters(void);

const struct test winetest_testlist[] =
{
    { "Connection", func_Connection },
    { "TransactionProperties", func_TransactionProperties },
    { "Parameters", func_Parameters },
    { 0, 0 }
};
