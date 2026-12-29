/* Host test of the local wireless layers (src/3ds_wl_net.c, src/3ds_wl_rfu.c) over a simulated radio that loses frames. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "3ds_wl.h"

#define QUEUE 512

typedef struct {
    uint16_t src;
    uint16_t len;
    uint32_t at;
    uint8_t data[1500];
    bool used;
} Frame;

typedef struct {
    uint32_t now;
    unsigned lossPercent;
    unsigned delayMs;
    uint32_t seed;
    Frame inbox[WL_MAX_NODES + 1][QUEUE];
} Air;

typedef struct {
    Air *air;
    uint16_t node;
} Radio;

static unsigned Rand(Air *air)
{
    air->seed = air->seed * 1664525u + 1013904223u;
    return air->seed >> 16;
}

static bool RadioSend(void *user, uint16_t dest, const void *data, uint16_t len)
{
    Radio *r = user;
    Air *air = r->air;

    if (Rand(air) % 100 < air->lossPercent)
        return true;                            /* lost on the way: the sender cannot tell */
    for (unsigned i = 0; i < QUEUE; ++i)
        if (!air->inbox[dest][i].used)
        {
            Frame *f = &air->inbox[dest][i];

            f->used = true;
            f->src = r->node;
            f->len = len;
            f->at = air->now + air->delayMs;
            memcpy(f->data, data, len);
            return true;
        }
    return false;
}

static bool RadioRecv(void *user, uint16_t *src, void *data, uint16_t max, uint16_t *len)
{
    Radio *r = user;
    Air *air = r->air;
    Frame *best = NULL;

    for (unsigned i = 0; i < QUEUE; ++i)
    {
        Frame *f = &air->inbox[r->node][i];

        if (f->used && f->at <= air->now && (!best || f->at < best->at))
            best = f;
    }
    if (!best || best->len > max)
        return false;
    *src = best->src;
    *len = best->len;
    memcpy(data, best->data, best->len);
    best->used = false;
    return true;
}

static uint32_t RadioNow(void *user)
{
    return ((Radio *)user)->air->now;
}

typedef struct {
    Radio radio;
    WlNet net;
    WlRfu rfu;
} Node;

static void NodeInit(Node *n, Air *air, uint16_t node, uint16_t id)
{
    WlBackend io = {&n->radio, RadioSend, RadioRecv, RadioNow};

    n->radio.air = air;
    n->radio.node = node;
    WlNet_Init(&n->net, &io, node);
    WlRfu_Init(&n->rfu, &n->net, id);
}

static void Tick(Air *air, Node **nodes, int count, unsigned ms)
{
    for (unsigned t = 0; t < ms; ++t)
    {
        ++air->now;
        for (int i = 0; i < count; ++i)
            WlRfu_Step(&nodes[i]->rfu);
    }
}

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); exit(1); } } while (0)

static void TestNet(unsigned loss)
{
    static Air air;
    Node a, b;
    uint32_t sent = 0, got = 0;

    memset(&air, 0, sizeof(air));
    air.lossPercent = loss;
    air.delayMs = 3;
    air.seed = 12345;
    NodeInit(&a, &air, 1, 0x100);
    NodeInit(&b, &air, 2, 0x200);
    for (unsigned ms = 0; ms < 60000; ++ms)
    {
        uint16_t src;
        WlMessage msg;

        ++air.now;
        if (ms % 7 == 0 && sent < 600 && WlNet_Pending(&a.net, 2) < WL_WINDOW)
        {
            uint8_t body[8];

            memcpy(body, &sent, 4);
            memset(body + 4, (int)(sent & 0xFF), 4);
            CHECK(WlNet_Send(&a.net, 2, body, 8), "send");
            ++sent;
        }
        WlNet_Step(&a.net);
        WlNet_Step(&b.net);
        while (WlNet_Pop(&b.net, &src, &msg))
        {
            uint32_t number;

            memcpy(&number, msg.data, 4);
            CHECK(src == 1 && msg.len == 8 && number == got && msg.data[4] == (number & 0xFF), "message %u arrived as %u", got, number);
            ++got;
        }
        while (WlNet_Pop(&a.net, &src, &msg))
            CHECK(false, "a stream nobody sends on");
    }
    CHECK(got == 600, "with %u%% loss %u of 600 messages arrived", loss, got);
}

static void TestSilent(void)
{
    static Air air;
    Node a, b;
    uint16_t lost = 0;
    uint8_t m = 1;

    memset(&air, 0, sizeof(air));
    air.delayMs = 1;
    NodeInit(&a, &air, 1, 1);
    NodeInit(&b, &air, 2, 2);
    CHECK(WlNet_Send(&a.net, 2, &m, 1), "send");
    for (unsigned ms = 0; ms < WL_SILENT_MS + 500; ++ms)
    {
        ++air.now;
        WlNet_Step(&a.net);         /* b never steps: it is gone */
        if (WlNet_PopLost(&a.net, &lost))
            break;
    }
    CHECK(lost == 2, "a silent node is reported lost (%u)", lost);
    WlNet_Lose(&a.net, 3);
    WlNet_Lose(&a.net, 0);                                  /* not a node: nothing */
    CHECK(WlNet_PopLost(&a.net, &lost) && lost == 3 && !WlNet_PopLost(&a.net, &lost), "a node that left is reported lost at once");
    CHECK(!WlNet_Send(&a.net, 1, &m, 1) && WlNet_Pending(&a.net, 1) == 0, "no sending to oneself");
    for (unsigned i = 0; i < WL_WINDOW + 4; ++i)
    {
        bool ok = WlNet_Send(&a.net, 2, &m, 1);

        CHECK(ok == (i < WL_WINDOW), "the window holds %u messages (message %u %s)", WL_WINDOW, i, ok ? "taken" : "refused");
    }
}

static int Cmd(WlRfu *rfu, unsigned command, const uint32_t *params, unsigned count, uint32_t *ack)
{
    uint32_t req[WL_RFU_ACK_WORDS + 4];

    req[0] = 0x99660000u | count << 8 | command;
    for (unsigned i = 0; i < count; ++i)
        req[1 + i] = params[i];
    return WlRfu_Command(rfu, req, ack);
}

static void Configure(Node *n, const char *game, const char *user, unsigned slots)
{
    uint32_t p[6] = {0}, ack[WL_RFU_ACK_WORDS];
    uint8_t *b = (uint8_t *)p;
    uint8_t sum = 0;

    b[0] = 0x34;
    b[1] = 0x12;
    memcpy(b + 2, game, strlen(game) < 13 ? strlen(game) : 13);
    memcpy(b + 16, user, strlen(user) < 8 ? strlen(user) : 8);
    for (int i = 0; i < 8; ++i)
        sum = (uint8_t)(sum + b[2 + i] + b[16 + i]);
    b[15] = (uint8_t)~sum;
    CHECK(Cmd(&n->rfu, WLC_RESET, NULL, 0, ack) == 1 && ack[0] == 0x99660090u, "reset acknowledged");
    CHECK(Cmd(&n->rfu, WLC_GAME_CONFIG, p, 6, ack) == 1 && ack[0] == 0x99660096u, "game config acknowledged");
    p[0] = ((uint32_t)(0x3C | (4 - slots)) << 16) | 0x0200u;
    CHECK(Cmd(&n->rfu, WLC_SYSTEM_CONFIG, p, 1, ack) == 1 && ack[0] == 0x99660097u, "system config acknowledged");
}

static void TestUnknown(void)
{
    static Air air;
    Node a;
    uint32_t ack[WL_RFU_ACK_WORDS];

    memset(&air, 0, sizeof(air));
    NodeInit(&a, &air, 1, 7);
    CHECK(Cmd(&a.rfu, 0x3A, NULL, 0, ack) == 2 && ack[0] == 0x996601EEu && ack[1] == 1, "an unused command in range is refused with 1");
    CHECK(Cmd(&a.rfu, 0x77, NULL, 0, ack) == 2 && ack[0] == 0x996601EEu && ack[1] == 2, "an unknown command is refused with 2");
    CHECK(Cmd(&a.rfu, WLC_SC_START, NULL, 0, ack) == 2 && ack[0] == 0x996601EEu, "a host cannot start before it has its game data");
    {
        uint32_t bad[2] = {0x12340000u | WLC_RESET, 0};

        CHECK(WlRfu_Command(&a.rfu, bad, ack) == 2 && ack[0] == 0x996601EEu, "a request without the 0x9966 mark is refused");
    }
}

/* One host (node 1) and `children` children (nodes 2...): they find each other, connect, and trade frames. */
static void TestLink(unsigned children, unsigned loss)
{
    static Air air;
    Node host, kid[3];
    Node *all[4];
    uint32_t ack[WL_RFU_ACK_WORDS], p[8] = {0}, req[WL_RFU_ACK_WORDS];
    unsigned words;

    memset(&air, 0, sizeof(air));
    air.delayMs = 2;
    air.lossPercent = loss;
    air.seed = 99 + children + loss;
    NodeInit(&host, &air, 1, 0x1111);
    all[0] = &host;
    for (unsigned i = 0; i < children; ++i)
    {
        NodeInit(&kid[i], &air, (uint16_t)(2 + i), (uint16_t)(0x2000 + i));
        all[1 + i] = &kid[i];
    }
    Configure(&host, "POKEMON FIRE", "ALEX", 4);
    for (unsigned i = 0; i < children; ++i)
        Configure(&kid[i], "POKEMON FIRE", i ? "BEA" : "CARLOS", 4);
    {
        uint32_t members = 0;

        for (unsigned i = 0; i < 1 + children; ++i)
            members |= 1u << (1 + i);
        WlRfu_SetMembers(&host.rfu, members & ~2u);
        for (unsigned i = 0; i < children; ++i)
            WlRfu_SetMembers(&kid[i].rfu, members & ~(1u << (2 + i)));
    }
    CHECK(Cmd(&host.rfu, WLC_SC_START, NULL, 0, ack) == 1 && ack[0] == 0x99660099u, "host starts");
    CHECK(((Cmd(&host.rfu, WLC_SYSTEM_STATUS, NULL, 0, ack), ack[1]) >> 24) == WL_STATE_HOST_OPEN, "state: host open");

    for (unsigned i = 0; i < children; ++i)
    {
        uint32_t id;
        const uint8_t *e = (const uint8_t *)(ack + 1);
        unsigned tries = 0;
        uint8_t sum = 0;

        CHECK(Cmd(&kid[i].rfu, WLC_SP_START, NULL, 0, ack) == 1, "child searches");
        do
        {
            Tick(&air, all, 1 + (int)children, 20);
            words = (unsigned)Cmd(&kid[i].rfu, WLC_SP_POLL, NULL, 0, ack);
        } while (words == 1 && ++tries < 200);
        CHECK(words == 8 && (ack[0] >> 8 & 0xFF) == 7, "the child lists one host: %u words", words);
        id = (uint32_t)(e[0] | e[1] << 8);
        CHECK(id == 0x1111, "the host's id (0x%X)", id);
        CHECK(e[4] == 0x34 && e[5] == 0x12 && memcmp(e + 6, "POKEMON FIRE", 12) == 0 && memcmp(e + 20, "ALEX", 4) == 0, "game data and name as set");
        for (int k = 0; k < 8; ++k)
            sum = (uint8_t)(sum + e[6 + k] + e[20 + k]);
        CHECK((uint8_t)~sum == e[19], "the checksum librfu verifies (%02X vs %02X)", (uint8_t)~sum, e[19]);
        CHECK(Cmd(&kid[i].rfu, WLC_SP_END, NULL, 0, ack) == 1, "search ends");
        p[0] = id;
        CHECK(Cmd(&kid[i].rfu, WLC_CP_START, p, 1, ack) == 1 && ack[0] == 0x9966009Fu, "connect starts");
        tries = 0;
        do
        {
            Tick(&air, all, 1 + (int)children, 20);
            Cmd(&kid[i].rfu, WLC_CP_POLL, NULL, 0, ack);
        } while ((ack[1] >> 24) == 1 && ++tries < 200);
        CHECK((ack[1] >> 24) == 0 && (ack[1] >> 16 & 0xFF) == i && (ack[1] & 0xFFFF) == 0x1111, "child %u connected in slot %u (word 0x%08X)", i, i, ack[1]);
        CHECK(Cmd(&kid[i].rfu, WLC_CP_END, NULL, 0, ack) == 2 && (ack[1] >> 24) == 0, "connect ends");
    }
    Tick(&air, all, 1 + (int)children, 50);
    words = (unsigned)Cmd(&host.rfu, WLC_SC_POLL, NULL, 0, ack);
    CHECK(words == 1 + children, "the host lists %u children (%u words)", children, words);
    for (unsigned i = 0; i < children; ++i)
        CHECK((ack[1 + i] & 0xFFFF) == 0x2000 + i && (ack[1 + i] >> 16 & 0xFF) == i, "child %u as the host lists it (0x%08X)", i, ack[1 + i]);
    Cmd(&host.rfu, WLC_LINK_STATUS, NULL, 0, ack);
    CHECK((ack[1] & 0xFF) != 0 && (children < 2 || (ack[1] >> 8 & 0xFF) != 0) && (children >= 2 || (ack[1] >> 8 & 0xFF) == 0), "link status shows the slots used");

    /* A frame cycle: the host sends 9 bytes and changes the clock; each child sees it, answers with its own, and the host
     * learns they all did. */
    for (unsigned round = 0; round < 3; ++round)
    {
        uint8_t hostBody[12];

        /* Each child sends a frame of 3 + its slot bytes and hands the clock over. */
        for (unsigned i = 0; i < children; ++i)
        {
            uint8_t kidBody[8];

            memset(kidBody, 0x40 + (int)(round * 16 + i), sizeof(kidBody));
            p[0] = (uint32_t)(3 + i) << (8 + 5 * i);
            memcpy(&p[1], kidBody, 8);
            CHECK(Cmd(&kid[i].rfu, WLC_DATA_TX_AND_CHANGE, p, 3, ack) == 1 && ack[0] == 0x996600A5u, "child sends and changes");
            CHECK(WlRfu_IsSlave(&kid[i].rfu), "the child console is the clock slave now");
        }
        memset(hostBody, 0xA0 + (int)round, sizeof(hostBody));
        p[0] = 9;                                           /* the header: the host's size in bytes */
        memcpy(&p[1], hostBody, 12);
        CHECK(Cmd(&host.rfu, WLC_DATA_TX_AND_CHANGE, p, 4, ack) == 1 && ack[0] == 0x996600A5u, "host sends and changes");
        CHECK(WlRfu_IsSlave(&host.rfu), "the host console is the clock slave now");

        for (unsigned i = 0; i < children; ++i)
        {
            int n = 0;
            unsigned tries = 0;

            while (!(n = WlRfu_PollSlave(&kid[i].rfu, req)) && tries++ < 600)
                Tick(&air, all, 1 + (int)children, 5);
            CHECK(n == 1 && req[0] == 0x99660028u, "child %u is told the host's frame is there (%d words, 0x%08X)", i, n, req[0]);
            CHECK(!WlRfu_IsSlave(&kid[i].rfu), "and is the master again");
            words = (unsigned)Cmd(&kid[i].rfu, WLC_DATA_RX, NULL, 0, ack);
            CHECK(words == 1 + 1 + 3 && (ack[0] >> 8 & 0xFF) == 4 && (ack[1] & 0x7F) == 9, "child %u reads %u words, size %u", i, words, ack[1] & 0x7F);
            CHECK(memcmp(ack + 2, hostBody, 9) == 0, "the host's bytes arrive whole");
            CHECK(Cmd(&kid[i].rfu, WLC_DATA_RX, NULL, 0, ack) == 1, "and only once");
        }
        {
            unsigned seen = 0, turns = 0;

            /* With lost frames some children answer later: the host takes what is there, waits again, takes the rest. */
            while (seen != (1u << children) - 1 && turns++ < 600)
            {
                int n = 0;
                unsigned tries = 0, at = 0;
                const uint8_t *got;

                while (!(n = WlRfu_PollSlave(&host.rfu, req)) && tries++ < 600)
                    Tick(&air, all, 1 + (int)children, 5);
                CHECK(n >= 1 && (req[0] & 0xFF) == 0x28, "the host is told data is ready (%d words, 0x%08X)", n, req[0]);
                words = (unsigned)Cmd(&host.rfu, WLC_DATA_RX, NULL, 0, ack);
                got = (const uint8_t *)(ack + 2);
                for (unsigned i = 0; words > 1 && i < children; ++i)
                {
                    unsigned size = ack[1] >> (8 + 5 * i) & 0x1F;

                    if (!size)
                        continue;
                    CHECK(size == 3 + i && !(seen >> i & 1), "child %u's size in the host's header (0x%08X)", i, ack[1]);
                    for (unsigned k = 0; k < size; ++k)
                        CHECK(got[at + k] == 0x40 + round * 16 + i, "child %u's byte %u", i, k);
                    at += size;
                    seen |= 1u << i;
                }
                if (seen != (1u << children) - 1)
                {
                    CHECK(Cmd(&host.rfu, WLC_MS_CHANGE, NULL, 0, ack) == 1, "the host waits again");
                    Tick(&air, all, 1 + (int)children, 5);
                }
            }
            CHECK(seen == (1u << children) - 1, "the host got every child's frame (mask %u)", seen);
        }
    }

    /* A burst: the host sends three frames before the child reads (as TCP may hand them over together); the child reads all three, in
     * order, then nothing: a frame that comes while another is unread waits behind it instead of overwriting it. */
    {
        unsigned tries = 0;

        for (unsigned f = 0; f < 3; ++f)
        {
            uint8_t body[12];

            memset(body, 0xC0 + (int)f, sizeof(body));
            p[0] = 9;
            memcpy(&p[1], body, 12);
            CHECK(Cmd(&host.rfu, WLC_DATA_TX, p, 4, ack) == 1, "the host sends frame %u", f);
        }
        while (kid[0].rfu.rxqCount[0] < 2 && tries++ < 600)
            Tick(&air, all, 1 + (int)children, 5);
        for (unsigned f = 0; f < 3; ++f)
        {
            words = (unsigned)Cmd(&kid[0].rfu, WLC_DATA_RX, NULL, 0, ack);
            CHECK(words == 1 + 1 + 3 && ((const uint8_t *)(ack + 2))[0] == 0xC0 + f, "the child reads frame %u of the burst, in order", f);
        }
        CHECK(Cmd(&kid[0].rfu, WLC_DATA_RX, NULL, 0, ack) == 1 && kid[0].rfu.rxDropped == 0, "then nothing, and none was dropped");
    }

    /* A child leaves: the host, waiting as the slave, is told which slot and that it is gone. */
    {
        uint32_t mask[1] = {1};
        int n = 0;
        unsigned tries = 0;

        CHECK(Cmd(&kid[0].rfu, WLC_DISCONNECT, mask, 1, ack) == 1 && ack[0] == 0x996600B0u, "the child disconnects");
        CHECK(Cmd(&host.rfu, WLC_MS_CHANGE, NULL, 0, ack) == 1 && WlRfu_IsSlave(&host.rfu), "the host waits");
        /* Until the goodbye arrives an exchange may still pass: the host does not wait for each answer. */
        while ((!(n = WlRfu_PollSlave(&host.rfu, req)) || (req[0] & 0xFF) == 0x28) && tries++ < 600)
        {
            if (n)
                Cmd(&host.rfu, WLC_MS_CHANGE, NULL, 0, ack);
            Tick(&air, all, 1 + (int)children, 5);
        }
        CHECK(n == 2 && req[0] == 0x99660129u && (req[1] & 0xFF) == 1 && (req[1] >> 8 & 0xFF) == 0,
              "the host hears slot 0 left (%d words, 0x%08X 0x%08X)", n, req[0], req[1]);
        Cmd(&host.rfu, WLC_SLOT_STATUS, NULL, 0, ack);
        CHECK(ack[1] == children - 1, "the host has %u children now", children - 1);
    }
    /* A child's goodbye right behind its last frame (the last step of a trade's exit): the host still reads that frame, and is told the
     * slot is gone only after it has. */
    if (children >= 2)
    {
        uint8_t body[12];
        unsigned tries = 0;
        const uint8_t *got;

        memset(body, 0xD7, sizeof(body));
        p[0] = 3u << (8 + 5 * 1);                           /* the header: slot 1's size in bytes */
        memcpy(&p[1], body, 12);
        CHECK(Cmd(&kid[1].rfu, WLC_DATA_TX, p, 4, ack) == 1, "the last child sends its last frame");
        CHECK(Cmd(&kid[1].rfu, WLC_DISCONNECT, NULL, 0, ack) == 1, "and leaves at once");
        while (!(host.rfu.rxNew[1] || host.rfu.leaveNode) && tries++ < 600)
            Tick(&air, all, 1 + (int)children, 5);
        Tick(&air, all, 1 + (int)children, 5);
        CHECK(host.rfu.childUsed[1], "its slot is kept while the frame is unread");
        words = (unsigned)Cmd(&host.rfu, WLC_DATA_RX, NULL, 0, ack);
        got = (const uint8_t *)(ack + 2);
        CHECK(words > 1 && (ack[1] >> 13 & 0x1F) == 3 && got[0] == 0xD7 && got[2] == 0xD7, "the host reads the last frame (%u words, header 0x%08X)", words, ack[1]);
        for (tries = 0; host.rfu.childUsed[1] && tries < 20; ++tries)
            Tick(&air, all, 1 + (int)children, 5);
        CHECK(!host.rfu.childUsed[1] && (host.rfu.lostSlots & 2), "then the slot is lost");
    }
    printf("link with %u children and %u%% loss: ok\n", children, loss);
}

static void Exchange(Air *air, Node *a, Node *b, unsigned ms)
{
    Node *both[2] = {a, b};

    Tick(air, both, 2, ms);
}

/* The child connects to the host it sees and is in its first slot. */
static void Connect(Air *air, Node *host, Node *kid, const char *when)
{
    uint32_t ack[WL_RFU_ACK_WORDS], p[1] = {0};
    unsigned tries = 0, words;

    Cmd(&kid->rfu, WLC_SP_START, NULL, 0, ack);
    do
    {
        Exchange(air, host, kid, 20);
        words = (unsigned)Cmd(&kid->rfu, WLC_SP_POLL, NULL, 0, ack);
    } while (words == 1 && ++tries < 50);                   /* a second: a beacon goes five times in it */
    CHECK(words == 8, "%s: the child sees the host", when);
    p[0] = ack[1] & 0xFFFF;
    Cmd(&kid->rfu, WLC_SP_END, NULL, 0, ack);
    Cmd(&kid->rfu, WLC_CP_START, p, 1, ack);
    Exchange(air, host, kid, 200);
    Cmd(&kid->rfu, WLC_CP_POLL, NULL, 0, ack);
    CHECK((ack[1] >> 24) == 0 && host->rfu.childUsed[0], "%s: the child connects", when);
}

/* Two consoles of one room that stay in it: a link that ends and is made again, and one that stops for longer than WL_SILENT_MS (the HOME
 * Menu) and comes back. Each time they must see and reach one another at once, though only one of them started its numbers again. */
static void TestAgain(void)
{
    static Air air;
    Node host, kid;
    uint32_t ack[WL_RFU_ACK_WORDS];

    memset(&air, 0, sizeof(air));
    air.delayMs = 2;
    NodeInit(&host, &air, 1, 0x1111);
    NodeInit(&kid, &air, 2, 0x2222);
    Configure(&host, "POKEMON FIRE", "ALEX", 4);
    Configure(&kid, "POKEMON FIRE", "BEA", 4);
    WlRfu_SetMembers(&host.rfu, 1u << 2);
    WlRfu_SetMembers(&kid.rfu, 1u << 1);
    Cmd(&host.rfu, WLC_SC_START, NULL, 0, ack);
    Connect(&air, &host, &kid, "first");

    Cmd(&kid.rfu, WLC_DISCONNECT, NULL, 0, ack);
    Exchange(&air, &host, &kid, 50);
    CHECK(!host.rfu.childUsed[0], "the child left");
    Connect(&air, &host, &kid, "after the child left");

    {
        uint32_t slots[1] = {1};

        Cmd(&host.rfu, WLC_DISCONNECT, slots, 1, ack);
        Exchange(&air, &host, &kid, 50);
        CHECK(kid.rfu.state == WL_STATE_IDLE, "the host dropped the child");
        Connect(&air, &host, &kid, "after the host dropped it");
    }

    /* the child stops while linked: the host gives its slot up, and the child hears of it when it goes on */
    for (unsigned t = 0; t < WL_SILENT_MS + 1000; ++t)
    {
        ++air.now;
        WlRfu_Step(&host.rfu);
    }
    CHECK(!host.rfu.childUsed[0], "the host gave the silent child up");
    memset(air.inbox[2], 0, sizeof(air.inbox[2]));          /* what waited for the child did not fit in its radio's queue */
    Exchange(&air, &host, &kid, 500);
    CHECK(kid.rfu.state == WL_STATE_IDLE && kid.rfu.lostSlots, "the child learns that its link is over");
    Connect(&air, &host, &kid, "after the child had stopped");
    puts("links made again: ok");
}

/* A seat's numbers are cleared on one side only while messages wait on both: everything sent afterwards arrives, once and in order. */
static void TestRestart(unsigned loss)
{
    static Air air;
    Node a, b;
    uint16_t src;
    WlMessage msg;
    uint8_t next[2] = {100, 100};

    memset(&air, 0, sizeof(air));
    air.delayMs = 3;
    air.lossPercent = loss;
    air.seed = 7 + loss;
    NodeInit(&a, &air, 1, 1);
    NodeInit(&b, &air, 2, 2);
    for (unsigned ms = 0; ms < 4000; ++ms)
    {
        uint8_t m = (uint8_t)(ms / 50);

        ++air.now;
        if (ms < 1500 && ms % 50 == 0)
        {
            WlNet_Send(&a.net, 2, &m, 1);
            WlNet_Send(&b.net, 1, &m, 1);
        }
        if (ms == 1520)
            WlNet_Forget(&a.net, 2);
        if (ms >= 2000 && ms < 3000 && ms % 50 == 0)
        {
            m = (uint8_t)(100 + (ms - 2000) / 50);
            WlNet_Send(&a.net, 2, &m, 1);
            WlNet_Send(&b.net, 1, &m, 1);
        }
        WlNet_Step(&a.net);
        WlNet_Step(&b.net);
        for (int side = 0; side < 2; ++side)
            while (WlNet_Pop(side ? &b.net : &a.net, &src, &msg))
                if (msg.len == 1 && msg.data[0] >= 100)
                {
                    CHECK(msg.data[0] == next[side], "side %d: message %u came as %u", side, next[side], msg.data[0]);
                    ++next[side];
                }
    }
    CHECK(next[0] == 120 && next[1] == 120, "after a restart, with %u%% loss: %u and %u of 20 arrived", loss, next[0] - 100, next[1] - 100);
    CHECK(!WlNet_PopLost(&a.net, &src) && !WlNet_PopLost(&b.net, &src), "and nobody was taken for lost");
}

/* A link over the internet: the consoles are `delay` ms apart. The host's game goes on at every frame all the same, and what each says
 * arrives whole and in order; when the child stops reading, the host is held before a frame is dropped. */
static void TestFar(unsigned delay)
{
    static Air air;
    Node host, kid;
    Node *both[2] = {&host, &kid};
    uint32_t ack[WL_RFU_ACK_WORDS], req[WL_RFU_ACK_WORDS], p[3];
    unsigned steps = 0, atHost = 0, atKid = 0, sent = 0, held = 0;

    memset(&air, 0, sizeof(air));
    air.delayMs = 2;
    NodeInit(&host, &air, 1, 0x1111);
    NodeInit(&kid, &air, 2, 0x2222);
    Configure(&host, "POKEMON FIRE", "ALEX", 4);
    Configure(&kid, "POKEMON FIRE", "BEA", 4);
    WlRfu_SetMembers(&host.rfu, 1u << 2);
    WlRfu_SetMembers(&kid.rfu, 1u << 1);
    Cmd(&host.rfu, WLC_SC_START, NULL, 0, ack);
    Connect(&air, &host, &kid, "far");
    air.delayMs = delay;
    Cmd(&kid.rfu, WLC_MS_CHANGE, NULL, 0, ack);
    for (unsigned frame = 0; frame < 700; ++frame)
    {
        int n;

        if (!WlRfu_IsSlave(&host.rfu))
        {
            p[0] = 4;
            p[1] = sent++;
            Cmd(&host.rfu, WLC_DATA_TX_AND_CHANGE, p, 2, ack);
        }
        for (unsigned ms = 0; ms < 16; ++ms)
        {
            Tick(&air, both, 2, 1);
            if (frame < 600 && WlRfu_PollSlave(&kid.rfu, req) > 0)
            {
                CHECK(Cmd(&kid.rfu, WLC_DATA_RX, NULL, 0, ack) == 3 && ack[2] == atKid, "the child reads frame %u", atKid);
                p[0] = 4u << 8;
                p[1] = atKid++;
                Cmd(&kid.rfu, WLC_DATA_TX_AND_CHANGE, p, 2, ack);
            }
        }
        while ((n = WlRfu_PollSlave(&host.rfu, req)) == 0)
            Tick(&air, both, 2, 1);
        if (n == 1 || (req[1] & 1))
            ++steps;
        else
        {
            ++held;
            --sent;                                         /* the game sends the same again: here, the next number is not used up */
        }
        if (Cmd(&host.rfu, WLC_DATA_RX, NULL, 0, ack) > 1)
        {
            CHECK(ack[2] == atHost, "the host reads answer %u", atHost);
            ++atHost;
        }
        if (n != 1 && !(req[1] & 1))
        {
            CHECK(frame >= 600, "the host is held only by a child that does not read (frame %u)", frame);
            break;
        }
        if (frame == 599)
            CHECK(steps == 600 && atKid > 580 && atHost > 570, "%u ms apart: %u steps, %u and %u read of 600", delay, steps, atKid, atHost);
    }
    CHECK(held == 1 && steps < 600 + WL_RFU_AHEAD + 2 && kid.rfu.rxDropped == 0, "the child stopped: held after %u steps, %u dropped", steps - 600,
          (unsigned)kid.rfu.rxDropped);
    CHECK(kid.net.peer[1].trip >= 2 * delay && kid.net.peer[1].trip <= 2 * delay + 20, "the round trip is known: %u ms", kid.net.peer[1].trip);
    printf("%u ms apart: ok\n", delay);
}

int main(void)
{
    TestNet(0);
    TestNet(20);
    TestNet(30);
    TestSilent();
    TestUnknown();
    TestLink(1, 0);
    TestLink(1, 15);
    TestLink(2, 10);
    TestRestart(0);
    TestRestart(20);
    TestAgain();
    TestFar(5);
    TestFar(30);
    TestFar(80);
    puts("wl_test ok");
    return 0;
}
