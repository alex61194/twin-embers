#ifndef CTR_CRASH_REPORT_H
#define CTR_CRASH_REPORT_H

/* The report the error screen leaves on the SD card (sdmc:/3ds/twinembers/crash.txt): what the screen said, which build it was
 * and the last lines the game logged before it stopped, so that a tester can send one small file without having switched the
 * log on first. The ring keeps the newest CTR_CRASH_LINES lines in RAM (only errors when port.log is off, every line when it is
 * on); the text is built here, apart from the console and the card, so the host test runs it. */

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define CTR_CRASH_LINES 16
#define CTR_CRASH_LINE_BYTES 160

typedef struct {
    char line[CTR_CRASH_LINES][CTR_CRASH_LINE_BYTES];
    unsigned count;                 /* lines ever pushed; the newest is (count - 1) % CTR_CRASH_LINES */
} CtrCrashRing;

/* Keep a line (its end-of-line dropped, cut to the room there is). */
static inline void CtrCrash_Push(CtrCrashRing *ring, const char *text)
{
    char *slot = ring->line[ring->count % CTR_CRASH_LINES];
    size_t n = strlen(text);

    while (n > 0 && (text[n - 1] == '\n' || text[n - 1] == '\r'))
        --n;
    if (n >= CTR_CRASH_LINE_BYTES)
        n = CTR_CRASH_LINE_BYTES - 1;
    memcpy(slot, text, n);
    slot[n] = 0;
    ring->count++;
}

/* The whole report in `out` (always ends in a newline and a 0; cut cleanly when it does not fit); its length. */
static inline size_t CtrCrash_Format(char *out, size_t size, const char *build, const char *heading, const char *title,
                                     const char *detail, const CtrCrashRing *ring, unsigned long uptimeMs)
{
    size_t len = 0;
    unsigned first = ring->count > CTR_CRASH_LINES ? ring->count - CTR_CRASH_LINES : 0;

    if (size == 0)
        return 0;
#define CTR_CRASH_ADD(...) do { if (len < size - 1) { int w_ = snprintf(out + len, size - len, __VA_ARGS__); \
                                    if (w_ > 0) len = (size_t)w_ >= size - len ? size - 1 : len + (size_t)w_; } } while (0)
    CTR_CRASH_ADD("twinembers crash report\n");
    CTR_CRASH_ADD("build: %s\n", build && *build ? build : "unknown");
    CTR_CRASH_ADD("uptime: %lu.%03lu s\n", uptimeMs / 1000ul, uptimeMs % 1000ul);
    CTR_CRASH_ADD("screen: %s\n", heading ? heading : "");
    CTR_CRASH_ADD("reason: %s\n", title ? title : "");
    if (detail && *detail)
        CTR_CRASH_ADD("detail: %s\n", detail);
    CTR_CRASH_ADD("last %u log line(s):\n", ring->count - first);
    for (unsigned i = first; i < ring->count; ++i)
        CTR_CRASH_ADD("  %s\n", ring->line[i % CTR_CRASH_LINES]);
#undef CTR_CRASH_ADD
    if (len > 0 && out[len - 1] != '\n' && len < size - 1)
        out[len++] = '\n';
    out[len] = 0;
    return len;
}

#endif
