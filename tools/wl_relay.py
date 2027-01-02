#!/usr/bin/env python3
"""Reference relay for Twin Embers internet play (docs/WL-RELAY-PROTOCOL.md, version 1).

    python3 tools/wl_relay.py [--host 0.0.0.0] [--port 47311] [--max-rooms 256] [--max-connections 1024]

It keeps rooms of up to 16 nodes and forwards each DATA message to its destination. It never looks inside a frame and
stores nothing about people. Standard library only.
"""
import argparse
import asyncio
import datetime
import json
import re
import struct
import sys
import time

VERSION = 1
HELLO, WELCOME, REJECT, JOINED, LEFT, DATA, PING, PONG, GIFT_REQ, GIFT_LIST = 1, 2, 3, 4, 5, 6, 7, 8, 9, 10
BAD_HELLO, BAD_VERSION, ROOM_FULL, BUILD_DIFFERS, RELAY_FULL = 1, 2, 3, 4, 5
MAX_NODES = 16
MAX_MESSAGE = 2048
MAX_DATA = 1500
HELLO_TIMEOUT = 10.0
IDLE_TIMEOUT = 60.0
MAX_BACKLOG = 256 * 1024      # bytes queued for one console before the relay gives up on it
ROOM_RE = re.compile(rb'^[A-Za-z0-9_-]{1,16}$')


GIFT_BYTES = 48            # one gift on the wire (docs/WL-RELAY-PROTOCOL.md, Mystery Gift)
GIFT_TITLE = 36            # its title, UTF-8 and a NUL
GIFT_MAX = 8
GIFT_ITEM, GIFT_POKEMON = 1, 2
LANGUAGES = ('en', 'es', 'de', 'fr')


def _day(text, end):
    """A gift date ('2027-01-31' or a full ISO time, UTC) as a timestamp; a bare date ends at the close of that day when `end`."""
    when = datetime.datetime.fromisoformat(text)
    if when.tzinfo is None:
        when = when.replace(tzinfo=datetime.timezone.utc)
    if end and len(text) <= 10:
        when += datetime.timedelta(days=1)
    return when.timestamp()


def load_gifts(path):
    """Read a gifts file (`{"gifts": [...]}`) and return its entries checked; raises ValueError naming the first mistake."""
    with open(path, encoding='utf-8') as f:
        doc = json.load(f)
    gifts = doc.get('gifts') if isinstance(doc, dict) else None
    if not isinstance(gifts, list):
        raise ValueError('gifts file: "gifts" must be a list')
    seen = set()
    out = []
    for g in gifts:
        gid = g.get('id')
        if not isinstance(gid, int) or not 1 <= gid <= 65535 or gid in seen:
            raise ValueError('gift id must be a number from 1 to 65535 and not repeated: %r' % (gid,))
        seen.add(gid)
        kind = g.get('kind')
        if kind == 'item':
            value, amount, held = g.get('item'), g.get('amount', 1), 0
            if not isinstance(amount, int) or not 1 <= amount <= 99:
                raise ValueError('gift %d: amount must be 1 to 99' % gid)
            code = GIFT_ITEM
        elif kind == 'pokemon':
            value, amount, held = g.get('species'), g.get('level', 5), g.get('held_item', 0)
            if not isinstance(amount, int) or not 1 <= amount <= 100:
                raise ValueError('gift %d: level must be 1 to 100' % gid)
            if not isinstance(held, int) or not 0 <= held <= 65535:
                raise ValueError('gift %d: held_item must be an item number' % gid)
            code = GIFT_POKEMON
        else:
            raise ValueError('gift %d: kind must be "item" or "pokemon"' % gid)
        if not isinstance(value, int) or not 1 <= value <= 65535:
            raise ValueError('gift %d: item / species must be a game number' % gid)
        title = g.get('title')
        if isinstance(title, str):
            title = {'en': title}
        if not isinstance(title, dict) or not isinstance(title.get('en'), str):
            raise ValueError('gift %d: title needs at least an "en" text' % gid)
        for lang, text in title.items():
            if lang not in LANGUAGES or not isinstance(text, str) or not text or len(text.encode('utf-8')) > GIFT_TITLE - 1:
                raise ValueError('gift %d: title %r must be a 1 to %d byte text in en, es, de or fr' % (gid, lang, GIFT_TITLE - 1))
        out.append({'id': gid, 'code': code, 'shiny': bool(g.get('shiny')) and code == GIFT_POKEMON, 'value': value, 'amount': amount, 'held': held,
                    'title': title, 'from': _day(g['from'], False) if g.get('from') else None,
                    'until': _day(g['until'], True) if g.get('until') else None})
    return out


def gift_list(gifts, language, now=None):
    """The body of a GIFT_LIST: a count and the gifts in force now (at most GIFT_MAX), 48 bytes each, little-endian:
    id u16, kind u8, flags u8 (bit 0 shiny), item or species u16, amount or level u8, 0, held item u16, 0 u16, title[36]."""
    now = time.time() if now is None else now
    lang = LANGUAGES[language] if 0 <= language < len(LANGUAGES) else 'en'
    live = [g for g in gifts if (g['from'] is None or now >= g['from']) and (g['until'] is None or now < g['until'])][:GIFT_MAX]
    body = bytes([len(live)])
    for g in live:
        title = (g['title'].get(lang) or g['title']['en']).encode('utf-8')[:GIFT_TITLE - 1]
        body += struct.pack('<HBBHBBHH', g['id'], g['code'], 1 if g['shiny'] else 0, g['value'], g['amount'], 0, g['held'], 0)
        body += title.ljust(GIFT_TITLE, b'\0')
    return body


def frame(kind, body=b''):
    payload = bytes([kind]) + body
    return struct.pack('<H', len(payload)) + payload


class Room:
    def __init__(self, code, build):
        self.code = code
        self.build = build
        self.nodes = {}            # node number -> Client

    def free_node(self):
        for n in range(1, MAX_NODES + 1):
            if n not in self.nodes:
                return n
        return 0

    def mask_without(self, node):
        mask = 0
        for n in self.nodes:
            if n != node:
                mask |= 1 << n
        return mask


class Relay:
    def __init__(self, max_rooms, max_connections, max_per_address=8, log=False, gifts=None):
        self.rooms = {}
        self.connections = 0
        self.max_rooms = max_rooms
        self.max_connections = max_connections
        self.max_per_address = max_per_address
        self.per_address = {}
        self.log = log
        self.gifts = gifts or []      # load_gifts(): what GIFT_REQ is answered with

    def note(self, *what):
        """One line per room event on stderr when --log is given: rooms by their name (a hash of the code), never addresses."""
        if self.log:
            print(time.strftime('%Y-%m-%d %H:%M:%S'), *what, file=sys.stderr, flush=True)

    async def handle(self, reader, writer):
        peer = writer.get_extra_info('peername')
        address = peer[0] if peer else None
        if self.connections >= self.max_connections or self.per_address.get(address, 0) >= self.max_per_address:
            writer.write(frame(REJECT, bytes([RELAY_FULL])))
            await self.close(writer)
            return
        self.connections += 1
        self.per_address[address] = self.per_address.get(address, 0) + 1
        room = None
        node = 0
        try:
            hello = await asyncio.wait_for(self.read_message(reader), HELLO_TIMEOUT)
            if hello is None or hello[0] != HELLO or len(hello) < 19:
                await self.reject(writer, BAD_HELLO)
                return
            version, build, rlen = hello[1], hello[2:18], hello[18]
            code = hello[19:19 + rlen]
            if version != VERSION:
                await self.reject(writer, BAD_VERSION)
                return
            if len(code) != rlen or not ROOM_RE.match(code):
                await self.reject(writer, BAD_HELLO)
                return
            room = self.rooms.get(code)
            if room is None:
                if len(self.rooms) >= self.max_rooms:
                    await self.reject(writer, RELAY_FULL)
                    room = None
                    return
                room = Room(code, bytes(build))
                self.rooms[code] = room
            elif room.build != bytes(build):
                await self.reject(writer, BUILD_DIFFERS)
                room = None
                return
            node = room.free_node()
            if node == 0:
                await self.reject(writer, ROOM_FULL)
                room = None
                return
            writer.write(frame(WELCOME, struct.pack('<BI', node, room.mask_without(node))))
            self.note('room', code.decode(), 'node', node, 'joined;', len(room.nodes) + 1, 'in the room,', self.connections, 'connected')
            others = list(room.nodes.values())
            room.nodes[node] = writer
            for other in others:
                self.send(other, frame(JOINED, bytes([node])))
            while True:
                message = await asyncio.wait_for(self.read_message(reader), IDLE_TIMEOUT)
                if message is None:
                    break
                kind = message[0]
                if kind == PING:
                    self.send(writer, frame(PONG))
                elif kind == GIFT_REQ:
                    # Only a relay started with --gifts answers; an older relay ignores the type and the console gives up after its wait.
                    if self.gifts and len(message) >= 3 and message[1] == 1:
                        self.send(writer, frame(GIFT_LIST, gift_list(self.gifts, message[2])))
                elif kind == DATA and 2 <= len(message) <= 2 + MAX_DATA:
                    target = room.nodes.get(message[1])
                    if target is not None and message[1] != node:
                        self.send(target, frame(DATA, bytes([node]) + message[2:]))
        except (asyncio.TimeoutError, asyncio.IncompleteReadError, ConnectionError, OSError):
            pass
        finally:
            self.connections -= 1
            self.per_address[address] -= 1
            if not self.per_address[address]:
                del self.per_address[address]
            if room is not None and node:
                self.note('room', room.code.decode(), 'node', node, 'left')
            if room is not None and node and room.nodes.get(node) is writer:
                del room.nodes[node]
                for other in list(room.nodes.values()):
                    self.send(other, frame(LEFT, bytes([node])))
                if not room.nodes and self.rooms.get(room.code) is room:
                    del self.rooms[room.code]
            await self.close(writer)

    @staticmethod
    async def read_message(reader):
        header = await reader.readexactly(2)
        (length,) = struct.unpack('<H', header)
        if length < 1 or length > MAX_MESSAGE:
            return None
        return await reader.readexactly(length)

    @staticmethod
    def send(writer, data):
        if writer.is_closing():
            return
        if writer.transport.get_write_buffer_size() > MAX_BACKLOG:
            writer.close()          # a console that stopped reading: its queue would grow without end
            return
        try:
            writer.write(data)
        except (ConnectionError, OSError):
            pass

    async def reject(self, writer, reason):
        writer.write(frame(REJECT, bytes([reason])))
        try:
            await writer.drain()
        except (ConnectionError, OSError):
            pass

    @staticmethod
    async def close(writer):
        try:
            writer.close()
            await writer.wait_closed()
        except (ConnectionError, OSError):
            pass


async def serve(args):
    relay = Relay(args.max_rooms, args.max_connections, args.max_per_address, args.log, args.gift_list)
    server = await asyncio.start_server(relay.handle, args.host, args.port)
    port = server.sockets[0].getsockname()[1]
    print('LISTEN %d' % port, flush=True)
    async with server:
        await server.serve_forever()


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--host', default='0.0.0.0')
    ap.add_argument('--port', type=int, default=47311, help='0 picks a free port (printed as LISTEN <port>)')
    ap.add_argument('--max-rooms', type=int, default=256)
    ap.add_argument('--max-connections', type=int, default=1024)
    ap.add_argument('--max-per-address', type=int, default=8, help='connections one address may hold at once')
    ap.add_argument('--log', action='store_true', help='a line on stderr per console joining or leaving (rooms by name, no addresses)')
    ap.add_argument('--gifts', help='a JSON file of Mystery Gifts to offer (docs/WL-RELAY-PROTOCOL.md); read once at start')
    args = ap.parse_args()
    args.gift_list = load_gifts(args.gifts) if args.gifts else []
    try:
        asyncio.run(serve(args))
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == '__main__':
    sys.exit(main())
