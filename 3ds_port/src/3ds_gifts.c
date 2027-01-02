#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "3ds_gifts.h"

bool CtrGift_ValidSpecies(unsigned species)
{
    return (species >= 1 && species <= 251) || (species >= 277 && species <= CTR_GIFT_SPECIES_MAX);
}

bool CtrGift_ValidItem(unsigned item)
{
    return item >= 1 && item <= CTR_GIFT_ITEM_MAX;
}

static uint16_t Le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

int CtrGift_Decode(const uint8_t *body, size_t len, CtrGift out[CTR_GIFT_MAX])
{
    size_t count, kept = 0;

    if (len < 1)
        return 0;
    count = body[0];
    if (count > CTR_GIFT_MAX || len != 1 + count * CTR_GIFT_BYTES)
        return 0;                           /* a list is exactly its count; anything else is not one */
    for (size_t i = 0; i < count; ++i)
    {
        const uint8_t *g = body + 1 + i * CTR_GIFT_BYTES;
        CtrGift *o = &out[kept];
        unsigned value = Le16(g + 4), amount = g[6], held = Le16(g + 8);

        if (Le16(g) == 0 || g[7] != 0 || Le16(g + 10) != 0 || (g[3] & ~CTR_GIFT_SHINY))
            continue;                       /* id 0, or bytes this version does not know: not a gift it can vouch for */
        if (g[2] == CTR_GIFT_ITEM)
        {
            if (!CtrGift_ValidItem(value) || amount < 1 || amount > 99 || held != 0 || g[3] != 0)
                continue;
        }
        else if (g[2] == CTR_GIFT_POKEMON)
        {
            if (!CtrGift_ValidSpecies(value) || amount < 1 || amount > 100 || (held != 0 && !CtrGift_ValidItem(held)))
                continue;
        }
        else
            continue;
        o->id = Le16(g);
        o->kind = g[2];
        o->flags = g[3];
        o->value = (uint16_t)value;
        o->amount = (uint8_t)amount;
        o->held = (uint16_t)held;
        memcpy(o->title, g + 12, CTR_GIFT_TITLE - 1);
        o->title[CTR_GIFT_TITLE - 1] = 0;
        o->title[strlen(o->title)] = 0;
        for (char *c = o->title; *c; ++c)
            if ((unsigned char)*c < 0x20 || *c == 0x7f)
                *c = ' ';
        if (!o->title[0])
            continue;                       /* a gift without a name cannot be shown */
        ++kept;
    }
    return (int)kept;
}

bool CtrGift_Taken(const CtrGiftLedger *ledger, uint16_t id)
{
    for (unsigned i = 0; i < ledger->count; ++i)
        if (ledger->ids[i] == id)
            return true;
    return false;
}

void CtrGift_MarkTaken(CtrGiftLedger *ledger, uint16_t id)
{
    if (id == 0 || CtrGift_Taken(ledger, id))
        return;
    if (ledger->count >= CTR_GIFT_LEDGER_MAX)
    {
        memmove(ledger->ids, ledger->ids + 1, (CTR_GIFT_LEDGER_MAX - 1) * sizeof(ledger->ids[0]));
        ledger->count = CTR_GIFT_LEDGER_MAX - 1;
    }
    ledger->ids[ledger->count++] = id;
}

void CtrGift_LedgerParse(CtrGiftLedger *ledger, const char *text)
{
    const char *line = text;

    memset(ledger, 0, sizeof(*ledger));
    while (line && *line)
    {
        if (strncmp(line, "gifts=", 6) == 0)
        {
            const char *p = line + 6;

            while (*p && *p != '\n' && *p != '\r')
            {
                char *end;
                unsigned long id = strtoul(p, &end, 10);

                if (end == p)
                    break;
                if (id >= 1 && id <= 65535)
                    CtrGift_MarkTaken(ledger, (uint16_t)id);
                p = *end == ',' ? end + 1 : end;
            }
            return;
        }
        line = strchr(line, '\n');
        if (line)
            ++line;
    }
}

size_t CtrGift_LedgerFormat(const CtrGiftLedger *ledger, char *out, size_t size)
{
    size_t n = 0;
    int w = snprintf(out, size, "gifts=");

    if (w < 0 || (size_t)w >= size)
        return 0;
    n = (size_t)w;
    for (unsigned i = 0; i < ledger->count; ++i)
    {
        w = snprintf(out + n, size - n, "%s%u", i ? "," : "", ledger->ids[i]);
        if (w < 0 || (size_t)w >= size - n)
            return 0;
        n += (size_t)w;
    }
    if (n + 2 > size)
        return 0;
    out[n++] = '\n';
    out[n] = 0;
    return n;
}
