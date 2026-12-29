#!/usr/bin/env python3
"""Is a relay up, and how fast is it? python3 tools/check_relay.py HOST:PORT [--seconds 20]

Two test consoles join a room of their own (a random name and build id, so nobody else is in it) and send each other 60 small
frames a second, as a link does. Prints the time to connect, the round trip through the relay and what was lost. Exit code 0 when
every frame came back. Standard library only; the protocol is docs/WL-RELAY-PROTOCOL.md.
"""
import argparse
import os
import socket
import struct
import sys
import threading
import time

HELLO, WELCOME, REJECT, JOINED, LEFT, DATA = 1, 2, 3, 4, 5, 6
REASONS = {1: 'malformed hello', 2: 'version not supported', 3: 'room full', 4: 'build id differs', 5: 'the relay is full'}


def message(kind, body=b''):
    return struct.pack('<HB', len(body) + 1, kind) + body


def read(sock):
    def exactly(n):
        out = b''
        while len(out) < n:
            part = sock.recv(n - len(out))
            if not part:
                raise ConnectionError('the relay closed the connection')
            out += part
        return out
    body = exactly(struct.unpack('<H', exactly(2))[0])
    return body[0], body[1:]


def join(address, build, room):
    start = time.perf_counter()
    sock = socket.create_connection(address, 10)
    took = (time.perf_counter() - start) * 1000
    sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    sock.sendall(message(HELLO, bytes([1]) + build + bytes([len(room)]) + room))
    kind, body = read(sock)
    if kind == REJECT:
        raise ConnectionError('refused: ' + REASONS.get(body[0], 'reason %d' % body[0]))
    if kind != WELCOME:
        raise ConnectionError('unexpected answer %d' % kind)
    return sock, body[0], took


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('relay', help='host:port')
    ap.add_argument('--seconds', type=float, default=20)
    args = ap.parse_args()
    host, port = args.relay.rsplit(':', 1)
    build, room = os.urandom(16), b'check-' + os.urandom(5).hex().encode()
    try:
        a, node_a, took = join((host, int(port)), build, room)
        b, node_b, _ = join((host, int(port)), build, room)
    except OSError as error:
        print('DOWN: %s' % error)
        return 1
    print('connected in %.0f ms; nodes %d and %d' % (took, node_a, node_b))
    total, trips, failed = int(args.seconds * 60), [], []

    def echo():
        try:
            while True:
                kind, body = read(b)
                if kind == DATA:
                    b.sendall(message(DATA, bytes([node_a]) + body[1:]))
        except OSError:
            pass

    def collect():
        try:
            while len(trips) < total:
                kind, body = read(a)
                if kind == DATA:
                    trips.append((time.perf_counter() - struct.unpack_from('<d', body, 1)[0]) * 1000)
        except OSError as error:
            failed.append(error)

    threads = [threading.Thread(target=t, daemon=True) for t in (echo, collect)]
    for t in threads:
        t.start()
    start = time.perf_counter()
    try:
        for i in range(total):
            time.sleep(max(0, start + i / 60 - time.perf_counter()))
            a.sendall(message(DATA, bytes([node_b]) + struct.pack('<d', time.perf_counter()) + bytes(100)))
    except OSError as error:
        failed.append(error)
    threads[1].join(5)
    trips = sorted(trips)
    if trips:
        at = lambda p: trips[min(len(trips) - 1, int(len(trips) * p))]
        print('round trip console-relay-console-relay-console: median %.0f ms, 95%% %.0f, 99%% %.0f, worst %.0f' % (at(.5), at(.95), at(.99), trips[-1]))
    print('%d of %d frames came back' % (len(trips), total) + (' (%s)' % failed[0] if failed else ''))
    a.close()
    b.close()
    return 0 if len(trips) == total else 1


if __name__ == '__main__':
    sys.exit(main())
