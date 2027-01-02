# Twin Embers relay protocol, version 1 (key derivation 2)

Status: written 2026-11-18 together with the reference relay (`tools/wl_relay.py`) and the console's client
(`3ds_port/src/3ds_wl_inet.c`, sealing in `3ds_wl_crypto.c`). Tried on a computer only (`tools/test_wl_inet.py`,
`tools/test_wl_crypto.py`); nothing here has run on a console or
inside the game yet. It carries the frames of the local-wireless layer (`WlNet`, see `3ds_port/include/3ds_wl.h`)
over the internet, so people far apart can meet in a *room* as if they stood side by side. Anyone may run a relay:
this file is all a compatible one needs.

## Model

- A **room** is named by a short name (1 to 16 characters from `A-Z a-z 0-9 - _`). The first console that asks for a name
  creates the room; the room is gone when its last console leaves. A console does not choose the name: it is made from the
  players' secret code (see *Sealing*), so the relay never sees the code.
- A room holds up to **16 nodes**, numbered 1 to 16 as `WlNet` expects (the lowest free number is given).
- The relay **forwards** frames to the node they are addressed to and tells the others when somebody joins or leaves.
  It never reads, repairs or reorders what a frame carries: reliability is `WlNet`'s job (it numbers, acknowledges and
  resends), so a relay may be as simple as it likes.
- A room has a **build id** (16 bytes) that the first console sets and every later one must repeat. It stops two
  different builds, versions or languages from linking (the link code sends raw structures). The relay only compares
  it.
- There are no accounts and the relay stores nothing about people. The secret code is the only access control, so it
  should be long enough to guess badly and shared only with friends.
- The relay forwards **sealed frames**: it sees who talks to whom, when, and how much, but not what is said, and it
  cannot change a frame without the receiver noticing (see *Sealing*).

## Transport

TCP, no TLS (the console's TLS is limited and old). The console connects out, so no port forwarding is needed. The
default port is **47311**. Everything is little-endian.

A message on the stream is a 16-bit length `L` (1 to 2048) followed by `L` bytes; the first of them is the type.

| Type | Name | From | Body |
|---|---|---|---|
| 0x01 | HELLO | console | version `u8` (1), build id `u8[16]`, room length `u8` (1 to 16), room code bytes |
| 0x02 | WELCOME | relay | node `u8` (1 to 16), members `u32` (bit n set: node n is in the room, not this one) |
| 0x03 | REJECT | relay | reason `u8`; the relay then closes the connection |
| 0x04 | JOINED | relay | node `u8` |
| 0x05 | LEFT | relay | node `u8` |
| 0x06 | DATA | both | console to relay: destination node `u8`, bytes. Relay to console: source node `u8`, bytes |
| 0x07 | PING | console | (empty) |
| 0x08 | PONG | relay | (empty) |
| 0x09, 0x0A | GIFT_REQ, GIFT_LIST | console, relay | optional, see *Mystery Gift* |

REJECT reasons: 1 malformed HELLO or room code, 2 version not supported, 3 room full, 4 build id differs from the
room's, 5 the relay is full.

DATA carries 1 to 1500 bytes; `WlNet` sends at most 160 (`WL_MAX_PAYLOAD`) plus its 18-byte header. A frame for a node
that is not in the room is dropped without a word (a radio frame to nobody is lost the same way). A console never
receives its own frames.

## Sealing

Everything a console sends in a DATA message is sealed between consoles with ChaCha20-Poly1305 (RFC 8439). The relay holds
no key. `WlInet_Derive` (`3ds_port/src/3ds_wl_inet.c`) makes both the room name and the key from the players' secret code:

- `material = PBKDF2-HMAC-SHA-256(code, "TwinEmbers relay v2" + build id, rounds, 64 bytes)` (a code is 1 to 64 bytes), with `rounds` = **10000**
  when the code starts with `twinembers-private-` (a private room: its code is the only secret) and **4096** for any other (the public room and
  online.cfg's rooms: nothing in their key is secret enough to be worth more);
- `key = material[0..32)`: it seals the frames and is never sent nor hashed into anything the relay sees;
- `room name = first 16 hex characters of SHA-256("TwinEmbers room v2" + material[32..64))`: made from the other half, so the name the relay sees
  is not a hash of the key, and it is the name sent in HELLO.

The build id is in the key, so two different builds, versions or languages derive different rooms and never meet by mistake. Derivation 2 changed the
labels, so a console of an earlier test build (labels v1) never finds a room of this one, and the wire format (version 1 in HELLO) did not change: a relay
needs no update.

A private room's code is made of **16 digits** the players share (`twinembers-private-` and the 16 digits): chosen by the console that makes the
room (the NEW key of the keypad, from the console's random generator) and typed on the others. Sixteen random digits are about 53 bits: with the
10000 rounds, searching for them from a room name or from sealed frames is beyond what anyone will spend on a game (about 10^20 hashes), which a six-digit
PIN never was (a million codes: seconds on a computer with the old 4096 rounds, less with a graphics card).

**Cost of the derivation.** PBKDF2 makes its output in blocks of 32 bytes (the size of HMAC-SHA-256), and each block repeats the `rounds` iterations
on its own. Asking for 64 bytes is therefore **two blocks**: about twice the work of the 32 bytes the earlier derivation made with the same rounds.

| room | rounds | blocks | work, in units of the earlier derivation (4096 rounds, 1 block) |
| --- | --- | --- | --- |
| public (and online.cfg's rooms) | 4096 | 2 | 8192 / 4096 = **2.0** |
| private (`twinembers-private-` + 16 digits) | 10000 | 2 | 20000 / 4096 = **about 4.9** |

These are counts of HMAC iterations, not times: how long a console takes (Old 3DS and New 3DS, run on the game thread at join time or not) is
not measured, and only a console can say it. The second block buys no extra protection against someone who tests guesses: one guess against a room
name needs only block 2 and one guess against a sealed frame only block 1, each at `rounds` iterations, so the attacker's cost per guess stays at the
rounds and the doubling is paid by the players alone. It is the price of making the name from other output than the key; a name made from the key
by a one-way hash (`SHA-256("TwinEmbers room v2" + key)`, 32 bytes of output, one block) would keep the name and the key apart in the same way
and halve the players' work, but it changes the derivation again, so it is left as a decision to take with measured join times on an Old 3DS. The
rounds are unchanged here for that reason: no data yet justifies a different number, and 10000 rounds against 16 random digits does not depend on it.

A sealed DATA body (after the destination node, or the source node from the relay) is `nonce[12] ciphertext tag[16]`:

- the nonce is a random 8-byte session value chosen by the console for each connection, then a 32-bit little-endian count
  of frames sealed so far (a console stops sending before the count wraps);
- the associated data is two bytes, the sender's node and the destination node, so the relay cannot move a frame to
  another node or give it another sender: a frame that does not open is dropped and counted (`WlInet.dropped`).

What this does not do: a relay can still drop, delay or repeat frames (`WlNet` numbers, acknowledges and resends, so
repeats and gaps are survived, and a silent relay ends the session); anyone who learns the code can join and read the
room (there are no accounts: the code is what lets a player in, so it should go only to friends); a short or common code can be guessed offline by
whoever sees a room name or a sealed frame, at the cost of the PBKDF2 rounds for each guess, which is why a private room's code is 16 random digits and
the public room (a fixed code, in the open) is not a secret at all: anyone can join it and, for what it carries, read it. The same code with a
different build is simply another room.

## Rules

- The first message on a connection must be a HELLO within 10 seconds, or the relay closes it.
- A console that has sent nothing for 15 seconds sends a PING; the relay answers with a PONG. A relay closes a
  connection that has sent nothing for 60 seconds. A console also sends a PING when nothing at all has come from the relay for 15
  seconds, and closes the connection when nothing has come for 45 (the PONG is the sign of life), so a dead line is noticed at once.
- The nonce of a sealed frame is the sender's 8-byte session and a 4-byte counter that only goes up. A console keeps, for each node, the
  session and the highest counter it has opened and drops a frame that is not above it, or that names another session while the node is
  still in the room (JOINED and LEFT forget it), so a frame sent again by whoever carries it is not delivered twice.
- When a connection closes the relay sends LEFT for its node to the others and frees the number. A console that
  reconnects with the same room code gets a new node (and `WlNet` of the others forgets the old one on LEFT).
- A relay should keep the number of rooms and connections bounded and may refuse more with reason 5.
- Unknown types are ignored; a different version in HELLO is refused with reason 2.

## Mystery Gift (optional extension)

A relay may hand out **gifts** (a Pokemon or an item each) from a file its operator keeps. Two more message types, sent inside any joined room (the
console uses its own room, `twinembers-gifts`, so it never meets players). A relay that does not know them ignores them (see *Rules*), so the
console's request goes unanswered and it says the relay does not offer gifts; a console that does not know them never sends them. The HELLO
version stays 1.

| Type | Name | From | Body |
|---|---|---|---|
| 0x09 | GIFT_REQ | console | version `u8` (1), language `u8` (0 English, 1 Spanish, 2 German, 3 French: the language of the titles) |
| 0x0A | GIFT_LIST | relay | count `u8` (0 to 8), then `count` gifts of 48 bytes |

One gift (little-endian): `id u16` (1 to 65535, stays the same for the same gift: it is what the console remembers as taken), `kind u8` (1 item,
2 Pokemon), `flags u8` (bit 0: shiny, Pokemon only), `value u16` (the game's own item or species number), `amount u8` (how many of the item, 1 to 99; or
the Pokemon's level, 1 to 100), `0 u8`, `held u16` (the Pokemon's held item, 0 none), `0 u16`, `title[36]` (UTF-8, NUL-padded, at most 35 bytes).

The relay answers a GIFT_REQ with the gifts in force now (the file's `from` and `until` dates, UTC), at most eight, in the file's order. A GIFT_REQ of
a version it does not know, or with no body, gets no answer.

**Trust.** The list is not sealed: it comes from the relay, and whoever runs the relay decides what it offers. The console therefore accepts only
what the game can hold (species 1 to 251 and 277 to 411, items 1 to 374, amounts and levels in range, no key items, a title that is text) and
drops anything else, gift by gift. A gift is handed over only when the player taps *Take*, and only while the player is walking the field with nothing else going on, once per id and per save. The console keeps a file per trainer id (`gifts-<trainer id>.txt` beside the save) with the gift ids and the game's save counter when each was given, so a restart without saving offers the gift again.

**The file** (`python3 tools/wl_relay.py --gifts gifts.json`, read once at start; see `docs/RELAY-SERVER.md`):

```json
{"gifts": [
  {"id": 1, "kind": "item", "item": 4, "amount": 5, "title": {"en": "Five Poke Balls", "es": "Cinco Poke Balls"}},
  {"id": 2, "kind": "pokemon", "species": 25, "level": 5, "shiny": true, "held_item": 0, "title": "Shiny Pikachu",
   "from": "2027-01-01", "until": "2027-02-01"}
]}
```

`title` is a text (shown in every language) or texts by language (`en` is required; a language without one shows the English). `from` and
`until` are optional dates (an `until` date ends at the close of that day). A mistake in the file stops the relay at start with the reason.

## What a console does with it

`WlInet` (`3ds_port/src/3ds_wl_inet.c`) is a `WlBackend`: its `send` seals a frame and queues a DATA message to a node, its
`recv` hands back the DATA messages that arrived and opened, `now` is a millisecond clock. `WlNet` sits on top unchanged, and the
adapter emulation (`WlRfu`) on top of that, so the Union Room sees the room's players as people standing nearby.
The set of nodes comes from WELCOME, JOINED and LEFT (`WlInet_Members`, `WlInet_PopEvent`).

## Latency

The link layer exchanges a frame about every 17 ms. Trades, the Union Room and turn-based battles stay usable at
100 to 150 ms round trips; the real-time minigames do not and should not be offered over the internet.

## Using it

Run a relay anywhere with Python 3 (it needs nothing else): `python3 tools/wl_relay.py --host 0.0.0.0 --port 4700`.
It prints `LISTEN <port>` once it is ready. It sees only sealed frames and a room name derived from the code, never the code itself.

Each console reads `sdmc:/3ds/twinembers/online.cfg`, two lines:

```
relay=example.org:4700
code=a-room-code-both-players-know
```

Both players use the same relay, the same code and the same build of the game (the build is part of the key, so different builds never
meet). Without `code=` the console joins the relay's public room (`twinembers-public`). A build made with `TWIN_RELAY=host:port` has a
relay built in and needs no file at all. The MULTIPLAYER option (OPTIONS, Settings page) picks Online (the relay) or Local (the
console's own radio, UDS, to find people nearby); with no relay known the console plays locally. The ONLINE ROOM option next to it picks the relay's public room or a private room: PRIVATE asks for a 16-digit code on a keypad (the NEW key makes a random one, shown in groups of four to be read out to the friends; the others type
it), and everyone who has the same code meets in the room of `twinembers-private-<code>` (sealed with that code), away from the public room. How to run a relay on a free
always-on machine: [RELAY-SERVER.md](RELAY-SERVER.md).

Limits: a room holds at most 16 nodes; a relay refuses more rooms or connections than it was started with; the code is 1 to 64
characters. The sealing is a construction written for this project (PBKDF2-HMAC-SHA256, ChaCha20-Poly1305) from the RFCs and checked
against their test vectors, but it has not been reviewed by a cryptographer: treat a room code like a shared password for a game, not for
anything that matters.

## What was checked, and what needs a console

- On a computer: the C and an independent Python console derive the same key and room name for a public and for a private code
  (`tools/test_wl_inet.py`), the key and the name differ with the code and the build and the name is not a hash of the key
  (`3ds_port/tests/wl_inet_test.c`), the code rules and the generator's bias-free digits (`3ds_port/tests/settings_test.c`), the keypad and NEW
  (`3ds_port/tests/poketouch_options_test.c`, `poketouch_render_test.c`), the glue (`wl_glue_test.c`).
- **Needs a console (or Azahar):** that the console's generator (`ps:ps`, `PS_GenerateRandomBytes`) is there and NEW makes a different code each
  time (with no generator the key does nothing and the player can still type a code); the time of the 10000-round key on an Old 3DS and on a New 3DS
  (see "Cost of the derivation" below: 64 bytes of output are two HMAC-SHA-256 blocks, so a private room's key is about 4.9 times the work of the old
  one-block 4096-round key and the public room's about 2 times; nothing of this was measured on a console: time it from the join to the first welcome); that two
  consoles with the same 16 digits meet and one with another digit does not.
- Not done, on purpose: a password-authenticated key exchange (PAKE) so that a short PIN could be kept. The room name has to come from the code for
  two strangers to find each other, which makes any short code testable offline by whoever sees it; a long random code is what the console can do
  without more machinery, and it is checked by the tests above.

`tools/test_wl_e2e.py` runs two consoles' worth of FireRed's own wireless library through a relay on a computer (it needs a workspace made
by `tools/bootstrap.py`).
