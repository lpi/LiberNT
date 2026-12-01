#include <apitest.h>
#include <string.h>

START_TEST(strnlen)
{
    const char Counted[] = {'x', (char)0xe9, 'z'};
    const char Embedded[] = {'a', 0, 'z', 0};
    const char Text[] = "orbit";

    ok(strnlen(Text, 0) == 0, "Expected zero for a zero byte limit\n");
    ok(strnlen(Text, 3) == 3, "Expected the limit when it ends before the terminator\n");
    ok(strnlen(Text, 5) == 5, "Expected the limit when it excludes the terminator\n");
    ok(strnlen(Text, sizeof(Text)) == 5, "Expected the length without the terminator\n");
    ok(strnlen("", 1) == 0, "Expected zero for an empty string\n");
    ok(strnlen(Counted, sizeof(Counted)) == 3, "Expected the full count for a fixed byte array\n");
    ok(strnlen(Embedded, sizeof(Embedded)) == 1, "Expected the first zero to end the count\n");
}
