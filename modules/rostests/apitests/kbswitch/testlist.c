#define STANDALONE
#include <apitest.h>

extern void func_SubstitutedLayout(void);

const struct test winetest_testlist[] =
{
    { "SubstitutedLayout", func_SubstitutedLayout },
    { 0, 0 }
};
