/* Host test of the street lamps' own data (3ds_street_lamps.h). Where they stand on the game's maps is checked by
 * tools/test_street_lamps.py, which needs a bootstrapped tree. */
#include <assert.h>
#include <stdio.h>

#include "3ds_street_lamps.h"

#define TABLE(t) do { \
    unsigned count = sizeof(t) / sizeof(t[0]); \
    assert(count && count <= 32); \
    for (unsigned i = 0; i < count; ++i) \
        for (unsigned j = 0; j < i; ++j) \
            assert(t[i].x != t[j].x || t[i].y != t[j].y); \
} while (0)

int main(void)
{
    unsigned glass = 0;

    TABLE(kCtrLamps_ViridianCity);
    TABLE(kCtrLamps_PewterCity);
    TABLE(kCtrLamps_CeruleanCity);
    TABLE(kCtrLamps_VermilionCity);
    TABLE(kCtrBeacons_VermilionCity);
    TABLE(kCtrLamps_CeladonCity);
    TABLE(kCtrLamps_FuchsiaCity);
    TABLE(kCtrLamps_SaffronCity);
    for (unsigned y = 0; y < CTR_LAMP_HEIGHT; ++y)
        for (unsigned x = 0; x < CTR_LAMP_WIDTH; ++x)
        {
            char c = kCtrLampArt[y][x];

            assert(c && (c == '.') == !CtrStreetLamp_Pixel(x, y));
            assert(!CtrStreetLamp_Glass(x, y) == !(c == 'w' || c == 'y' || c == 'a'));
            /* Lit glass is all in the head: it is drawn over everything, people too. */
            assert(!CtrStreetLamp_Glass(x, y) || y < CTR_LAMP_HEAD);
            glass += CtrStreetLamp_Glass(x, y) != 0;
        }
    assert(glass);
    /* Standing still or a few pixels late, a lamp lands on the same metatile. */
    for (unsigned scroll = 0; scroll < 512; ++scroll)
        for (int metatile = -4; metatile < 30; ++metatile)
        {
            int at = metatile * 16 - (int)(scroll & 15);

            for (int late = -7; late <= 7; ++late) assert(CtrStreetLamp_Snap(at + late, scroll) == at);
        }
    puts("PASS street lamps");
    return 0;
}
