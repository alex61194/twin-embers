/* WlNet: reliable, ordered messages between the nodes of a session over a radio that may lose frames (3ds_wl.h).
 *
 * A radio frame is: 'W', a kind (1 data, 2 acknowledgement), the sequence number of the message (data), the number of
 * the next message expected from the receiver (always: it acknowledges everything before it), the length (data), the
 * sender's stream, the receiver's stream that the acknowledgement counts in (0: none heard yet), the oldest message the
 * sender still keeps, the sender's clock, the receiver's clock as it last came plus the time since (0: none came; what is missing to
 * now, when it arrives, is the round trip), and the message. A node keeps its messages for each peer in a small ring until the peer's number moves past them, and
 * sends again any that has waited WL_RESEND_MS. A peer sends only the message it expects next into the inbox; one
 * that is ahead is dropped (the sender will send it again) and one that is old is answered with an acknowledgement.
 *
 * One side may clear its numbers while the other keeps its own (a node silent for WL_SILENT_MS is given up, and was only
 * stopped). The stream numbers make that harmless: a receiver that meets a new stream counts from the oldest message its
 * sender keeps, and an acknowledgement of another stream is not taken for one of this. Without them the two never agreed
 * again: every message of the new stream looked old, or ahead, for as long as both stayed in the room. */
#include <string.h>

#include "3ds_wl.h"

enum { KIND_DATA = 1, KIND_ACK = 2, HEADER = WL_NET_HEADER };

static void Put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static uint16_t Get16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

void WlNet_Init(WlNet *net, const WlBackend *io, uint16_t self)
{
    memset(net, 0, sizeof(*net));
    net->io = *io;
    net->self = self;
    net->lastEpoch = (uint16_t)io->now(io->user);       /* any start: not the one of the session before */
}

static WlPeer *Peer(WlNet *net, uint16_t node)
{
    if (node < 1 || node > WL_MAX_NODES || node == net->self)
        return NULL;
    if (!net->peer[node].known)
    {
        memset(&net->peer[node], 0, sizeof(net->peer[node]));
        net->peer[node].known = true;
        if (++net->lastEpoch == 0)
            ++net->lastEpoch;
        net->peer[node].epoch = net->lastEpoch;
        net->peer[node].lastHeard = net->io.now(net->io.user);
        net->peer[node].resendMs = WL_RESEND_MS;
    }
    return &net->peer[node];
}

bool WlNet_Send(WlNet *net, uint16_t dest, const void *data, uint16_t len)
{
    WlPeer *p = Peer(net, dest);
    WlMessage *m;
    unsigned at;

    if (!p || len > WL_MAX_PAYLOAD || p->count >= WL_WINDOW)
        return false;
    at = (p->head + p->count) % WL_WINDOW;
    m = &p->window[at];
    m->len = len;
    if (len)
        memcpy(m->data, data, len);
    p->sentOnce[at] = false;
    if (p->count == 0)
        p->lastProgress = net->io.now(net->io.user);
    ++p->count;
    ++p->nextSeq;
    return true;
}

/* A clock's low 16 bits, never 0. */
static uint16_t Stamp(uint32_t ms)
{
    return (uint16_t)ms ? (uint16_t)ms : 1;
}

/* What every frame says of the two streams, and of the time. */
static void PutStreams(const WlNet *net, uint8_t *frame, const WlPeer *p)
{
    uint32_t now = net->io.now(net->io.user);

    Put16(frame + 14, Stamp(now));
    Put16(frame + 16, p->stamp ? Stamp(p->stamp + (now - p->lastHeard)) : 0);
    Put16(frame + 4, p->expect);
    Put16(frame + 8, p->epoch);
    Put16(frame + 10, p->theirEpoch);
    Put16(frame + 12, p->sendBase);
}

static void SendData(WlNet *net, uint16_t node, WlPeer *p, unsigned at, uint16_t seq)
{
    uint8_t frame[HEADER + WL_MAX_PAYLOAD];
    const WlMessage *m = &p->window[at];

    frame[0] = 'W';
    frame[1] = KIND_DATA;
    Put16(frame + 2, seq);
    PutStreams(net, frame, p);
    Put16(frame + 6, m->len);
    if (m->len)
        memcpy(frame + HEADER, m->data, m->len);
    net->io.send(net->io.user, node, frame, (uint16_t)(HEADER + m->len));
    p->ackOwed = false;
}

static void SendAck(WlNet *net, uint16_t node, WlPeer *p)
{
    uint8_t frame[HEADER];

    frame[0] = 'W';
    frame[1] = KIND_ACK;
    Put16(frame + 2, 0);
    PutStreams(net, frame, p);
    Put16(frame + 6, 0);
    net->io.send(net->io.user, node, frame, HEADER);
    p->ackOwed = false;
}

static void Lose(WlNet *net, uint16_t node)
{
    if (net->lostCount < WL_MAX_NODES)
        net->lost[net->lostCount++] = node;
    memset(&net->peer[node], 0, sizeof(net->peer[node]));
}

/* Whether `more` entries fit in the inbox. */
static bool InboxRoom(const WlNet *net, unsigned more)
{
    return net->inboxCount + more <= sizeof(net->inbox) / sizeof(net->inbox[0]);
}

static void InboxPut(WlNet *net, uint16_t src, const uint8_t *data, uint16_t len)
{
    unsigned at = (net->inboxHead + net->inboxCount) % (sizeof(net->inbox) / sizeof(net->inbox[0]));

    net->inbox[at].src = src;
    net->inbox[at].msg.len = len;
    if (data)
        memcpy(net->inbox[at].msg.data, data, len);
    ++net->inboxCount;
}

/* A round trip took `ms`: over the internet that is longer than the radio's WL_RESEND_MS, and with many messages under way every one of them
 * would be sent twice and more. */
static void Measured(WlPeer *p, uint32_t ms)
{
    uint32_t wait;

    if (ms > 30000u)                                /* no trip: a clock a step behind the other's reading of it */
        return;
    if (ms > 2u * WL_RESEND_MAX_MS)
        ms = 2u * WL_RESEND_MAX_MS;
    p->trip = (uint16_t)(p->trip ? (p->trip * 7u + ms + 7u) / 8u : ms);
    wait = p->trip + p->trip / 2u + 30u;
    p->resendMs = (uint16_t)(wait < WL_RESEND_MS ? WL_RESEND_MS : wait > WL_RESEND_MAX_MS ? WL_RESEND_MAX_MS : wait);
}

void WlNet_Step(WlNet *net)
{
    uint8_t frame[HEADER + WL_MAX_PAYLOAD];
    uint16_t src, len;
    uint32_t now = net->io.now(net->io.user);

    for (int budget = 0; budget < 64 && net->io.recv(net->io.user, &src, frame, sizeof(frame), &len); ++budget)
    {
        WlPeer *p;
        uint16_t ack, seq, size, moved, stream;

        if (len < HEADER || frame[0] != 'W' || (frame[1] != KIND_DATA && frame[1] != KIND_ACK))
            continue;
        p = Peer(net, src);
        if (!p)
            continue;
        p->lastHeard = now;
        p->stamp = Get16(frame + 14);
        if (Get16(frame + 16))
            Measured(p, (uint16_t)(Stamp(now) - Get16(frame + 16)));
        stream = Get16(frame + 8);
        if (stream != p->theirEpoch)
        {
            if (p->theirEpoch)                          /* it started again: whoever reads the messages is told, in its place among them */
            {
                if (!InboxRoom(net, 1))
                    continue;                           /* the sender will say it again */
                InboxPut(net, src, NULL, WL_LEN_RESTARTED);
            }
            p->theirEpoch = stream;
            p->expect = Get16(frame + 12);
        }
        ack = Get16(frame + 4);
        moved = Get16(frame + 10) == p->epoch ? (uint16_t)(ack - p->sendBase) : 0xFFFFu;    /* it does not count in this stream: no answer to it */
        if (moved > 0 && moved <= p->count)
        {
            p->head = (uint8_t)((p->head + moved) % WL_WINDOW);
            p->sendBase = (uint16_t)(p->sendBase + moved);
            p->count = (uint16_t)(p->count - moved);
            p->lastProgress = now;
        }
        if (frame[1] != KIND_DATA)
        {
            /* An acknowledgement that does not move on while messages wait means the oldest one is missing at the
             * other end: send it again now, not after the timer. Unless it left less than a round trip ago: then the
             * acknowledgement may be from before it arrived. */
            if (moved == 0 && p->count > 0 && p->sentOnce[p->head] && now - p->lastSent[p->head] > p->trip + p->trip / 4u)
                p->sentOnce[p->head] = false;
            continue;
        }
        seq = Get16(frame + 2);
        size = Get16(frame + 6);
        if (size > WL_MAX_PAYLOAD || (uint16_t)(HEADER + size) > len)
            continue;
        if (seq == p->expect && InboxRoom(net, 1))
        {
            InboxPut(net, src, frame + HEADER, size);
            ++p->expect;
        }
        p->ackOwed = true;      /* also for one that is old or ahead: the sender learns where we are */
    }
    for (uint16_t node = 1; node <= WL_MAX_NODES; ++node)
    {
        WlPeer *p = &net->peer[node];

        if (!p->known)
            continue;
        for (unsigned i = 0; i < p->count; ++i)
        {
            unsigned at = (p->head + i) % WL_WINDOW;

            if (!p->sentOnce[at] || now - p->lastSent[at] >= p->resendMs)
            {
                SendData(net, node, p, at, (uint16_t)(p->sendBase + i));
                p->sentOnce[at] = true;
                p->lastSent[at] = now;
            }
        }
        if (p->ackOwed)
            SendAck(net, node, p);
        if (p->count > 0 && now - p->lastProgress >= WL_SILENT_MS)
            Lose(net, node);
    }
}

bool WlNet_Pop(WlNet *net, uint16_t *src, WlMessage *msg)
{
    if (net->inboxCount == 0)
        return false;
    *src = net->inbox[net->inboxHead].src;
    *msg = net->inbox[net->inboxHead].msg;
    net->inboxHead = (uint8_t)((net->inboxHead + 1) % (sizeof(net->inbox) / sizeof(net->inbox[0])));
    --net->inboxCount;
    return true;
}

bool WlNet_PopLost(WlNet *net, uint16_t *node)
{
    if (net->lostCount == 0)
        return false;
    *node = net->lost[0];
    memmove(net->lost, net->lost + 1, (size_t)(net->lostCount - 1) * sizeof(net->lost[0]));
    --net->lostCount;
    return true;
}

void WlNet_Forget(WlNet *net, uint16_t node)
{
    if (node >= 1 && node <= WL_MAX_NODES)
        memset(&net->peer[node], 0, sizeof(net->peer[node]));
}

void WlNet_Lose(WlNet *net, uint16_t node)
{
    if (node >= 1 && node <= WL_MAX_NODES)
        Lose(net, node);
}

uint16_t WlNet_Pending(const WlNet *net, uint16_t dest)
{
    return dest >= 1 && dest <= WL_MAX_NODES ? net->peer[dest].count : 0;
}
