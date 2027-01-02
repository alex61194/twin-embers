#ifndef SLOTS_FIXTURE_H
#define SLOTS_FIXTURE_H
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void Put32(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

static void WriteSave(const char *path, const char *name, unsigned hours, unsigned counter, size_t trailer)
{
    static uint8_t img[131072 + 512];
    size_t i;
    FILE *f;

    memset(img, 0xFF, sizeof(img));
    for (i = 0; i < 14; ++i)
    {
        uint8_t *sec = img + 4096 * (14 + (i + 3) % 14);       /* the newer copy is in the second half, sectors rotated */
        memset(sec, 0, 4096);
        sec[0xFF4] = (uint8_t)((14 - 3 + i) % 14);             /* ids out of order */
        sec[0xFF4 + 1] = 0;
        Put32(sec + 0xFF8, 0x08012025u);
        Put32(sec + 0xFFC, counter);
    }
    for (i = 0; i < 14; ++i)                                    /* an older copy in the first half with another name */
    {
        uint8_t *sec = img + 4096 * i;
        memset(sec, 0, 4096);
        sec[0xFF4] = (uint8_t)i;
        Put32(sec + 0xFF8, 0x08012025u);
        Put32(sec + 0xFFC, counter - 1);
        if (i == 0)
            memcpy(sec, "\xBB\xBB\xBB\xFF", 4);
    }
    for (i = 14; i < 28; ++i)
    {
        uint8_t *sec = img + 4096 * i;
        if (sec[0xFF4] == 0)
        {
            size_t k;
            for (k = 0; name[k]; ++k)
                sec[k] = (uint8_t)(name[k] >= 'a' ? 0xD5 + name[k] - 'a' : name[k] >= 'A' ? 0xBB + name[k] - 'A' : 0xA1 + name[k] - '0');
            sec[k] = 0xFF;
            sec[0x0E] = hours;
            sec[0x0F] = hours >> 8;
            sec[0x10] = 42;
        }
    }
    f = fopen(path, "wb");
    assert(f);
    assert(fwrite(img, 1, 131072 + trailer, f) == 131072 + trailer);
    fclose(f);
}

#endif
