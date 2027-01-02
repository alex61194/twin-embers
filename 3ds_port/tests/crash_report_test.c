/* The crash report's text and the ring of last lines (3ds_crash_report.h). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "3ds_crash_report.h"

int main(void)
{
    static CtrCrashRing ring;
    char out[2048];
    char name[32];
    size_t len;

    /* no lines: the report still says what happened */
    len = CtrCrash_Format(out, sizeof(out), "v0.8.0", "twinembers error", "boom", NULL, &ring, 12345);
    assert(len == strlen(out) && out[len - 1] == '\n');
    assert(strstr(out, "build: v0.8.0\n") && strstr(out, "uptime: 12.345 s\n") && strstr(out, "reason: boom\n"));
    assert(strstr(out, "screen: twinembers error\n") && !strstr(out, "detail:") && strstr(out, "last 0 log line(s)"));

    /* more lines than the ring holds: the newest ones, oldest first, end-of-line dropped */
    for (int i = 0; i < 20; ++i) {
        snprintf(name, sizeof(name), "line %d\n", i);
        CtrCrash_Push(&ring, name);
    }
    len = CtrCrash_Format(out, sizeof(out), "", "h", "t", "two\nrows", &ring, 0);
    assert(strstr(out, "build: unknown\n") && strstr(out, "detail: two\nrows\n"));
    assert(strstr(out, "last 16 log line(s)"));
    assert(!strstr(out, "line 3\n") && strstr(out, "  line 4\n") && strstr(out, "  line 19\n"));
    assert(strstr(out, "  line 4\n") < strstr(out, "  line 19\n"));

    /* a long line is cut, not overrun */
    {
        char big[400];

        memset(big, 'x', sizeof(big) - 1);
        big[sizeof(big) - 1] = 0;
        CtrCrash_Push(&ring, big);
        len = CtrCrash_Format(out, sizeof(out), "b", "h", "t", NULL, &ring, 0);
        assert(len == strlen(out));
    }

    /* a small buffer: cut cleanly, always terminated, never past its size */
    for (size_t size = 1; size < 200; size += 7) {
        char small[200];

        memset(small, 'Z', sizeof(small));
        len = CtrCrash_Format(small, size, "b", "h", "t", NULL, &ring, 0);
        assert(len < size && small[len] == 0 && strlen(small) == len);
        assert(small[size] == 'Z' || size == sizeof(small));
    }
    puts("crash report test: pass");
    return 0;
}
