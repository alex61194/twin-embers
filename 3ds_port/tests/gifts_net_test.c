/* Asks a relay for its Mystery Gifts over a real connection: gifts_net_test PORT LANGUAGE. Prints one line per gift kept, "id kind value amount
 * held flags title", then "gifts_net_test ok N", or "gifts_net_test none" when the relay never answers. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#else
#include <unistd.h>
#endif

#include "3ds_gifts.h"
#include "3ds_wl_inet.h"

int main(int argc, char **argv)
{
    static WlInet net;
    uint8_t build[WL_INET_BUILD_BYTES] = {7, 7, 7}, body[WL_INET_GIFTS_BYTES];
    CtrGift gifts[CTR_GIFT_MAX];
    uint16_t len = 0;

    assert(argc >= 3);
#ifdef _WIN32
    { WSADATA wsa; assert(WSAStartup(MAKEWORD(2, 2), &wsa) == 0); }
#endif
    assert(WlInet_Connect(&net, "127.0.0.1", (uint16_t)atoi(argv[1]), "twinembers-gifts", build, 8000));
    assert(WlInet_RequestGifts(&net, (uint8_t)atoi(argv[2])));
    for (int i = 0; i < 100 && !len; ++i)
    {
        WlInet_Pump(&net);
        len = WlInet_TakeGifts(&net, body, sizeof(body));
#ifdef _WIN32
        Sleep(10);
#else
        usleep(10000);
#endif
    }
    if (!len)
    {
        puts("gifts_net_test none");
        return 0;
    }
    int n = CtrGift_Decode(body, len, gifts);
    for (int i = 0; i < n; ++i)
        printf("%u %u %u %u %u %u %s\n", gifts[i].id, gifts[i].kind, gifts[i].value, gifts[i].amount, gifts[i].held, gifts[i].flags, gifts[i].title);
    printf("gifts_net_test ok %d\n", n);
    WlInet_Close(&net);
    return 0;
}
