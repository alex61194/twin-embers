/*
 * Mystery Gift's request to the relay, on a thread of its own on the console (connecting blocks for seconds). It joins a room of its own
 * (a random name, so it never meets a player or another request), asks for the list, waits a few seconds and leaves. On a computer (the tests)
 * the request runs whole inside Start.
 */
#ifdef __DEVKITARM__
#include <3ds.h>
#else
#include <time.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "3ds_gift_screen.h"
#include "3ds_wl_glue.h"
#include "3ds_wl_inet.h"

#define CONNECT_MS 8000
#define ANSWER_STEPS 500            /* 10 ms each: five seconds for the GIFT_LIST */

static WlInet sNet;
static uint8_t sBody[WL_INET_GIFTS_BYTES];
static size_t sLen;
static int sResult;
static volatile int sState;         /* 0 idle, 1 running, 2 finished */
static volatile int sCancel;
static char sHost[64];
static uint16_t sPort;
static uint8_t sLanguage;

static void Nap(void)
{
#ifdef __DEVKITARM__
    svcSleepThread(10 * 1000000LL);
#else
    usleep(10000);
#endif
}

static void Run(void)
{
    static const uint8_t build[WL_INET_BUILD_BYTES] = {'g', 'i', 'f', 't'};
    char code[WL_INET_CODE_MAX + 1];
    uint32_t a, b;

#ifdef __DEVKITARM__
    a = (uint32_t)svcGetSystemTick();
    b = (uint32_t)osGetTime();
#else
    a = (uint32_t)time(NULL);
    b = (uint32_t)rand();
#endif
    snprintf(code, sizeof(code), "twinembers-gifts-%08lx%08lx", (unsigned long)a, (unsigned long)b);
    sResult = CTR_GIFT_NET_NO_SERVER;
    sLen = 0;
    if (!sCancel && WlInet_Connect(&sNet, sHost, sPort, code, build, CONNECT_MS))
    {
        sResult = CTR_GIFT_NET_NO_ANSWER;
        if (WlInet_RequestGifts(&sNet, sLanguage))
            for (int i = 0; i < ANSWER_STEPS && !sCancel && WlInet_Connected(&sNet); ++i)
            {
                uint16_t n;

                WlInet_Pump(&sNet);
                n = WlInet_TakeGifts(&sNet, sBody, sizeof(sBody));
                if (n)
                {
                    sLen = n;
                    sResult = CTR_GIFT_NET_LIST;
                    break;
                }
                Nap();
            }
        WlInet_Close(&sNet);
    }
    __sync_synchronize();
    sState = 2;
}

#ifdef __DEVKITARM__
static Thread sThread;

static void Job(void *unused)
{
    (void)unused;
    Run();
}

static void Join(void)
{
    if (sThread)
    {
        sCancel = 1;
        threadJoin(sThread, U64_MAX);
        threadFree(sThread);
        sThread = NULL;
    }
}
#endif

bool CtrGiftNet_Start(uint8_t language)
{
    const char *host;
    uint16_t port;

    if (sState == 1 || !CtrWl_GetRelay(&host, &port))
        return false;               /* a cancelled request still running ends within seconds: the screen says it cannot be reached */
#ifdef __DEVKITARM__
    {
        static bool registered;
        s32 priority = 0x30;

        Join();                     /* the last one is finished: free its thread */
        if (!registered)
            registered = atexit(Join) == 0;
        snprintf(sHost, sizeof(sHost), "%s", host);
        sPort = port;
        sLanguage = language;
        sCancel = 0;
        sState = 1;
        svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
        sThread = threadCreate(Job, NULL, 16 * 1024, priority + 1, -2, false);
        if (!sThread)
        {
            sState = 0;
            return false;
        }
    }
#else
    snprintf(sHost, sizeof(sHost), "%s", host);
    sPort = port;
    sLanguage = language;
    sCancel = 0;
    sState = 1;
    Run();
#endif
    return true;
}

int CtrGiftNet_Poll(uint8_t *body, size_t size, size_t *len)
{
    if (sState != 2)
        return CTR_GIFT_NET_WAIT;
    sState = 0;
    if (sResult == CTR_GIFT_NET_LIST)
    {
        if (sLen > size)
            return CTR_GIFT_NET_NO_ANSWER;
        memcpy(body, sBody, sLen);
        *len = sLen;
    }
    return sResult;
}

void CtrGiftNet_Cancel(void)
{
    sCancel = 1;
}
