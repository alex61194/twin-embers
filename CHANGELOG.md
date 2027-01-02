# Changelog

Twin Embers is a port of Pokémon FireRed (pret/pokefirered) to the Nintendo 3DS. This file lists what changed for the player in each release. It does not repeat the detail of the [documentation](docs/).

## Unreleased

### Added: everything by D-pad or by touch

- **SELECT hands the D-pad to the lower screen** and gives it back. While it is there the character does not walk: the D-pad moves a cursor over HOME's keys, the status plate and the map, A acts and B steps back. X still uses the registered item.
- **The map**: A on it, then the D-pad goes from place to place, A flies there once you can, L and R zoom. FLY chosen in the party opens it this way by itself.
- **OPTIONS**: UP and DOWN choose a row, LEFT and RIGHT change it, L and R turn the pages, B goes back. The jukebox, the room code keypad, Mystery Gift, the notebook and the status panel work the same way.
- **SORT**: SELECT changes the Bag's order; START opens the PC box's sort screen.
- **By touch**: a tap on the map goes on through a message in the field, and a tap on the lower screen works as A on the title screens and the intro.
- Checked on a computer only; not built for a console and not played.

### Changed

- **The lower screen, redesigned**: every screen is now the same Poké Ball. The red half holds the content, the black band crosses it, the white half has a title and a two-line note, and the ball's round button is the only way out. One cursor, a small Poké Ball, marks what the D-pad is on. The screens that change most:
  - *Bag*: the game's own bag next to six items instead of five, and a key with an icon for each pocket.
  - *Party* and *moves* in battle: bigger cards in two columns, each move in the colour of its type with its power and PP.
  - *Summary*: a large picture on every page and the stats as a hexagon, with a switch to the IVs and EVs.
  - *Pokédex*: the Pokémon standing on its ground, and Data, Area and Cry as tabs.
  - *Options*: pages with a name at the left instead of dots.
  - *YES / NO* and other questions: what is asked on a card, the answers under it.
  - *Notebook*: HOME's statistics, achievements and Nuzlocke pages have the whole screen, with three tabs; touch an achievement to read what it asks for.
  - *Jukebox*: two lists, music and cries, with the titles and the Pokémon's names; touch one to hear it.
  - *Mystery Gift*: four cards with each gift's picture.
  - *Save slots*: drawn as the rest of the game instead of lines of text. The data pack is now opened before the save, because that screen uses the game's font.
  - *Icons*: HOME's six keys, the running shoe and the battle menu's ball and shoe are redrawn larger (24 pixels instead of 16) and with smooth edges. The running shoes have a white tile with a flat switch, and the turbo's x1 to x4 and the X and Y of the shortcuts no longer touch the edge above. In battle the party's six balls are centred on their tray, and the lead's name, HP bar and numbers in their box.
- **Changing screen closes and opens the Poké Ball**: the red half comes down to the band, the button flashes and the next screen opens, in about 0.3 seconds. What you touch meanwhile still counts. Checked on a computer; not yet played or measured on a console.

### Added: jukebox, Center services and a nature mint

- **Jukebox** (OPTIONS, its own page): every tune of the game and every cry. The map's tune comes back when OPTIONS is left.
- **Center services** (Extras 1, off until chosen): in a Pokémon Center the party menu offers SERVICES: change a Pokémon's nature, learn an egg move, check its friendship. Recipe 0480.
- **Nature mint** (Extras 1, off until chosen): in the Celadon Game Corner's prize room the party menu offers MINT: a new nature for 2000 coins. Recipe 0480.
- The Extras texts in Spanish and French with an accented letter before a hex digit (líderes, difícil, spéciale, écrans) now compile whole.
- Checked on a computer only; not compiled for the console and not played.

### Added: the Extras pages of OPTIONS

Two new OPTIONS pages, Extras 1 and Extras 2, hold ten switches. All are off until chosen, and none changes the save. None of this has been played in the game or run in an emulator; each entry says what was checked.

- **Phys/Special:** the class of a move (Attack or Sp. Atk) follows the move, as in Gen 4, and not its type. The move cards say Physical or Special by the move too. Recipe 0420; checked on a computer only (`move_split_test`).
- **Sort:** the Bag's Items and Poké Balls pockets are put in order each time the Bag opens (not in a battle), and three buttons on the lower screen's Bag (A-Z, game order, amount) sort them again at once (recipes 0426, 0428). In the PC, the plate under PARTY and CLOSE BOX is a SORT button when nothing is in hand: its screen sorts the open box by name, number, level or type (recipe 0429, `3ds_box_sort.c`). The buttons and the box sort have not been tried on a console or an emulator.
- **Rematches:** a Pokémon Center heal makes ordinary trainers ready to fight again (not gym leaders, the Elite Four, the Champion, the rival, Giovanni, Team Rocket or the scientists). Recipe 0424.
- **Hard mode:** trainers' Pokémon are two levels and a tenth higher, and BAG is closed in trainer battles. Recipe 0421.
- **Statistics:** HOME's status panel gets a page with steps, battles, Pokémon caught, trainer battles, Pokémon Center visits and play time (tap the money block). Recipe 0425.
- **Autosave:** saves about every five minutes and after a Pokémon Center heal, at the first moment the player stands free on the map, with the lower screen's own save. Recipe 0423.
- **Screenshot:** L + R + SELECT writes both screens as one BMP to `sdmc:/3ds/twinembers/screenshots/`. The encoder was tested on a computer; reading the console's framebuffers was not.
- **Catch chance:** the quick ball's pill shows the chance of a catch with that ball. Recipe 0422.
- **Damage range:** the move card's note shows the estimated damage as a percent of the foe's HP, for single battles and moves with plain damage. Recipe 0422.
- **Shiny Charm:** about 1 in 2731 instead of 1 in 8192. The SHINY ODDS cheat still wins when it is set.

### Added: two more pages on HOME's status panel

Built on the Extras branch (it reuses the statistics page and its counters). Tap the money block of HOME's panel to page through them; the last page goes back to the panel. Not played or run in an emulator: the game-side code (recipe 0470) was not compiled, the drawing was rendered on a computer with the game's own font (`poketouch_render_test`), and `achievements_test` checks the goals and the settings.

- **Nuzlocke page** (only while NUZLOCKE is on): whether this area's catch is used, how many areas are used, the current level cap (when LEVEL CAPS is on), and a graveyard with the name and level of the last eight Pokémon lost. The graveyard keeps the last sixteen in the save's spare bytes next to the used-area bits; a new game clears it. Recipe 0470.
- **Achievements** (with STATISTICS): eighteen goals on three pages (steps, battles, trainer battles, Pokémon caught, Pokédex seen and caught, badges, Pokémon Center visits, play time), each with how far the count is. Reached goals are kept in `settings.cfg` (`achv=`), not in the save, so they survive a new game. They share the STATISTICS switch; a switch of their own is easy to add.

### Added

- **Nature and IVs at a glance in the Summary**: on STATS the stat a nature raises is red and the one it lowers blue, with a small arrow beside the number (an Adamant Pokémon shows Attack up and Sp. atk down; neutral natures show nothing). In the IV / EV view a one-word verdict on the IVs' total (Decent, Good, Very good, Outstanding, the thresholds of Gen 4's judge) stands above the list, and an IV of 31 is gold (recipe 0440). Checked on a computer; not yet played.
- **Egg steps on HOME**: the status panel shows a small Egg and how many steps the party's nearest Egg still needs to hatch, or "Hatching soon!" in its last 256 steps (recipe 0440). The game's own hatching scene is the notice when it happens. Checked on a computer; not yet played.
- **An error report on the card**: when the game stops with an error screen, it saves `/3ds/twinembers/crash.txt` with the reason, the build and the last lines it logged (the errors, or every line with port.log on), and says so on the screen, so a tester can send one small file. It covers the errors the game reports itself (missing or mismatched pack, damaged save, fatal errors); a hard crash of the console is not caught. Checked on a computer; not yet played.

### Added

- **Save slots and restoring a backup copy from the game.** Hold L while launching (or, once you have two or more saves, just launch) to open a lower-screen list of five slots. A plays a slot, X copies it to a free slot (for example one per Nuzlocke run), Y puts the copy from the last start or the one before back in place. Slot 1 is the same `twinembers.sav` as before; the others are `twinembers-2.sav` to `twinembers-5.sav`, each with its own `.bak` copies. Nothing deletes a save: a restore keeps the save it replaces as `.before-restore-N`. File handling and the screen's logic are tested on a computer; the screen itself is not yet played on a console.

### Added

- **Mystery Gift over the internet**: OPTIONS, *Mystery gift* (QoL page) asks the relay for its gifts, a Pokémon or an item each, and hands over the ones you choose; each is taken once per save (a restart without saving offers it again). A Pokémon goes to the party, or to the PC when the party is full; key items are never given. A relay started with `--gifts gifts.json` offers them, with dates and a title per language (`docs/WL-RELAY-PROTOCOL.md`, *Mystery Gift*); the public relay as it runs now offers none. Checked on a computer (`tools/test_gifts.py` and the screen drawn on a computer); not built for the console or played.

### Fixed

- **HOME's second line of text** at the bottom was cut by the edge of the screen.
- **"+" and "°" on the lower screen** were blank: the gains of a level-up had no sign, and the French "N° ID" no mark. The French "â" was missing too ("dégâts").
- **A damaged save no longer stops the game from starting.** If `twinembers.sav` is cut short or unreadable, the game now restores the copy it keeps from the previous start (`twinembers.sav.bak`, or `.bak.prev`), and keeps the damaged file as `twinembers.sav.bad`; before, it stopped with an error. Progress since that start is lost. Checked on a computer; not yet played.

## v0.8.0

Not published yet. Most of this has been checked on a computer or in an emulator, not played on a console; each entry says what was checked.

### Added

- **Text speed: Instant**, a fourth value of OPTIONS' *Text speed*: a message appears whole, up to the point where it waits for you. Pauses, prompts and text that runs by itself (link battles, the replay at the start) keep their time. The save still says Fast, so it stays readable by any other build; Instant is kept in `settings.cfg`. Checked on a computer; not yet played.
- **Lugia, Ho-Oh and Deoxys after the League.** The Mystic Ticket and the Aurora Ticket, given out only at events, are in the Key Items pocket once you have beaten the Champion, also in a save that beat them before (they come with the next map you enter). With the Rainbow Pass, the ferry in Vermilion City then goes to Navel Rock and Birth Island. Checked on a computer; not yet played.
- **Shiny Pokémon in their own colours on the map**: a shiny companion, and a shiny wild Pokémon seen in the grass, are drawn with HeartGold's shiny colours; before, they looked like any other. It needs a pack made again with this Builder; with an older pack they keep the normal colours. Checked on a computer; not yet played.
- **A shiny wild Pokémon makes an entrance on the map**: the first time it is on the screen you hear the battle's shiny sound and its gold stars turn around it; after that it twinkles now and then (recipe 0411). With *Wild display* on Silhouette nothing gives it away. Checked on a computer; not yet played.
- **Shiny Pokémon in the menus**: a gold star after the name (FireRed's own, from its Summary) and the icon in its shiny colours, in the party, the PC box, the Summary, the trade menu and the battle's buttons (recipe 0412). HeartGold has no shiny icons: their colours come from its shiny battle pictures, already in the pack, so no new pack is needed. In a multi battle the partner's are not marked, because the game does not send what tells them. Checked on a computer; not yet played.
- **The companion answers**: press A facing it and it turns to you, cries, and a message says how it is, in the language of the game: asleep, poisoned, burned, frozen, paralyzed or worn out if it is; if it is well, how fond it is of you, from wary to devoted, with a smile when it is fond. Each mood has two or three messages and none comes twice running (recipe 0410). It never gets in the way of a sign, an item or a person on the same tile. Checked on a computer; not yet played.
- **Street lamps at night** in Viridian, Pewter, Cerulean, Vermilion, Celadon, Fuchsia and Saffron: wrought iron lanterns that light the ground around them from dusk to dawn, and Vermilion's harbour beacons are lit too. They are there with OPTIONS' *Day/Night* on. Checked on a computer; not yet played.

### Changed

- **Pokémon on the map are never quite still**: the companion and the visible wild Pokémon move in place while they rest, as in HeartGold.
- **The companion jumps ledges** behind you, instead of walking onto the ledge and standing there, and catches up faster when it is left behind.

### Fixed

- **The *Shiny odds* cheat and the visible wild Pokémon**: the odds were rolled when the battle began, so one that looked ordinary on the map could turn out shiny in battle, and the map did not show the shinies the cheat promises. Now they are rolled when the wild appears, and what you see is what you fight (recipe 0411).
- **Companion**: hidden on the shore while you surfed, it could keep you from landing on its tile; standing on the tile of a person or a wild Pokémon, it could keep you from talking to them or starting the battle; in the Trade Center and the Colosseum it followed the first player of the room, whoever that was; and with a map's 16 people and objects all out, it could take the place of one of them.
- **Visible wild Pokémon**: they no longer appear with their heads already on the lower edge of the screen, vanish from the screen when they run away or when you walk into the next route or town, turn or start their battle in the middle of a step, or disappear just before the battle's transition.
- **Saves**: the companion and the visible wild Pokémon are no longer written in the save, where another copy of the game (or a GBA) would show a boy who blocks the way. A save made before is cleaned the next time you save. The companion and wild Pokémon points (recipe 0391) were checked on a computer; not yet played.
- **Wireless**: two consoles that stay in the same room can link up again after one of them leaves a link; before, the second try could never connect. When the link is lost, the game is told at once, and a leader whose radio is off no longer waits for ever. Both consoles need this version: it does not link with earlier ones.
- **Online rooms at full speed**: in the Trade Center, the Colosseum and everything linked over the internet the game took one step for each round trip to the other player, so the players walked at a fraction of their speed (11 steps a second instead of 60 with 60 ms between them). It now goes on at every frame, and waits only for a console that falls far behind.
- **Leaving the Union Room**: the receptionist's "I hope to see you again!" stayed on the lower screen for ever, with the upper screen frozen on the door, although the game had gone on. Her note now goes away with her message box, everything she says is on the lower screen from her first words, and the upper screen shows you walking away from the door. The same could happen after any talk with her of two messages or more (recipe 0382). Checked on a computer; not yet played.
- **Choosing Trade Center or Colosseum**: the choices stay on the lower screen under the receptionist's question until you answer; they went away after a moment, although a button still chose one (recipe 0383). Checked on a computer; not yet played.
- **The link counters, screen by screen** (recipe 0384): the groups you can join are on the lower screen, by name, and a tap joins one (the list was on neither screen); the questions and notices of the save before a link are in the note, not the question before them; Teala's long explanation turns its pages to the end instead of asking for OK again and again under the same words, and OK is there on the last page too (recipe 0385); the question about a new player is not covered by the leader's wait; quotes, parentheses and the small "er" of "1er" are drawn. Names read "Unirse al Grupo", "OK", "CC Azulona". Checked on a computer; not yet played.
- **Viridian City's Poke Mart, Spanish and French**: the shop's list of items and the clerk's reminder to see Prof. Oak were read one byte early. The shop had no real item in it and the reminder never came up. Every script, text and pointer of the game was then checked in English and Spanish against the ROMs, with no other fault (`tools/check_dialogues.py`). German and French were checked by their layout only. Checked on a computer; not yet played.
- **Choices on the lower screen** (recipe 0390): prices in the Game Corner's prize lists and the vending machine are whole and apart from the name ("Mystic Water  1,000 Coins"), long rows use the small letters, and a third row is no longer under BACK. Names read "TM13", "HM", "B1F", "Centro de Cambio", "PC del Prof. Oak". The player's PC says below what WITHDRAW, DEPOSIT and CANCEL do as you move; the upper screen kept the first one's text. The Cable Club's wait for the other players opens by itself. Checked on a computer; not yet played.
- **HEAL in the Party**: its YES and NO are on the lower screen (recipe 0400). They were on neither screen and a tap did nothing, although the buttons still answered. Checked on a computer; not yet played.
- **SAVE and POKéDEX beside the Bag, the Party and the Trainer Card** follow the START menu: they are off in the Safari Zone and the Union Room, where the game does not let you save (recipe 0401). Saving in the Safari Zone from the Bag lost the steps and balls left. Checked on a computer; not yet played.
- **EXP x8** (Cheats): a very large gain, such as a level 75 Dragonite's in a trainer battle, could take experience away; one gain is now 32,767 at most. **Infinite PP** does nothing in link battles, where it helped only one of the two players (recipe 0402). Checked on a computer; not yet played.
- **Nicknames of ten letters with an accent** ("NOSFÉRAPTI") are whole on the lower screen; they lost the last letter (recipe 0403). Checked on a computer; not yet played.
- **A blank or damaged save sector** is skipped when the save is read, without a lookup outside the game's table (recipe 0404).
- **Easy Chat** (the word-choosing screen of the Poke Mart questionnaire and others) no longer writes outside the game's memory when it opens, and neither does Magnitude's animation.
- **The intro on the whole 400x240 screen**: everything that comes in or leaves now does it past the screen's real sides, not at the old GBA edges in the middle of the picture. The Game Freak star and its trail cross the whole screen; Nidorino, Gengar and the grass of the fight enter from the sides; Nidorino's recoil and the last zoom are no longer cut. No frame between scenes shows cut or black strips any more. On the title, PRESS START and the red footer slide in from the right side whole, without repeated letters.
- **The intro with the 3D slider up**: the black bars keep their height in every scene (they moved from one scene to the next) and no strip is left open at the screen's sides.
- **Leaving the title alone until the intro starts again** no longer writes outside the game's task list, which could damage another variable (recipe 0365).
- **Universal-Updater**: the store offers the French game (`twinembers-fr.3dsx`), which it lacked.
- **Builder** (Windows and command line): when it ends it names the game that reads the pack, `twinembers-es.3dsx`, `-de` or `-fr` for those ROMs; it said `twinembers.3dsx` for all of them, which refuses their packs.
- **HOME Menu shortcut**: its description names the right version (v0.7.0 and v0.7.1 still said v0.5.1). For the next release's `.cia`.

The intro and title points were checked frame by frame on a computer, with the game's own intro code and the port's compositor drawn by a software stand-in for the GPU; not yet played.

## v0.7.1

### Added

- **Twin Embers in French** (PR #91 and following, by andyst-dev): `twinembers-fr.3dsx` is the French game, built from your own Pokémon Version Rouge Feu (France, Revision 0) with the lower screen's words in French. The Builder (desktop, command line and web page, which has an EN/ES/DE/FR selector) accepts the French ROM and makes its pack. The HOME Menu shortcut starts `twinembers-fr.3dsx` too (the shortcut's .cia is rebuilt for it). Checked on a computer (recipe, Builder and web tests); **not yet played**: the Easy Chat, the credits, the Trainer Card and Teachy TV are the first things to try.

### Changed

- **Battle pictures for Hilbert, Hilda, Nate and Rosa** (Emerald Lens 1.3.1, by Neon Skylar): the four HGSS-style looks of the Builder's *More characters to be* now bring their own back, front and intro pictures, so in battle, on the Trainer Card and in the intro the player is no longer FireRed's own trainer. The Builder pins Emerald Lens at commit bc4cda4 (the 22 sheets, 241 looks and the surf blobs pinned before are byte-identical there). Checked on a computer (Builder tests); not yet seen in the game.
- **Main menu: the save's card on the upper screen (test)**: with a save, the upper screen shows a Poke Ball card in place of the game's CONTINUE / NEW GAME window (the rows are the lower screen's pills): the player's name and play time on its strip, the Pokedex count, the place the game was saved, FireRed's eight badges and the team's icons. main_menu.c fills it (recipe 0360), the lower screen's pieces paint it and the compositor draws it over the whole top screen, following the screen's fades. Not played yet: checked by reading the code, a PC render of the card and the source audit only.
- **Safari Zone RETIRE on the lower screen (test)**: inside the Safari Zone the Trainer Card key of HOME reads RETIRE and gives the same prompt as START's RETIRE entry, with its YES/NO on the lower screen (recipe 0350).
- **Cable Club and Union Room receptionist on the lower screen (test)**: what the receptionist says, and the save she asks for before a link-up, is the white note of the lower screen in the Poke Ball look, like the Union Room's messages (recipe 0351).
- **Link trades on the lower screen (test)**: from the moment a trade starts (Trade Center, Wireless Club or the Union Room) the upper screen keeps the room with both players, and the whole trade is on the lower screen in the Poke Ball look: the choice of a Pokemon (as before), the Summary of your Pokemon or the partner's, the trade's animation over the whole lower screen, and the evolution a trade can bring. The upper screen no longer shows the game's own trade screens (recipe 0287). Not played yet: checked by reading the code and the source audit only.
- **Union Room messages on the lower screen (test)**: what the Union Room says in its message box (invitations to battle, chat or trade, "the other Trainer has left", the link's notices and the answers to a request) is no longer drawn over the room on the upper screen. The upper screen keeps the room with both players; the text is the white note of the lower screen in the Poke Ball look, a message of several parts shows the part the game is on, and while the game waits for A there is an OK pill to give it. The question above a YES/NO or a list ("Will you accept the battle challenge?") is in the same note. Recipe 0310. Not played yet: checked by reading the code and the source audit only.
- **Other players' Trainer Card and the Cable Club link-up on the lower screen (test)**: a partner's Trainer Card (from the Union Room, the Cable Club or the link START menu) is drawn on the lower screen in the Poke Ball look, front and back, while the upper screen keeps the room with both players (recipe 0340). A tap on the back of a link card closes it (FireRed does not flip a link card back), and the Union Room's "waiting for the trainer to finish reading" shows as the note. The link card's Pokedex row and play time now come from the card itself, not from your save. After the Cable Club receptionist, the wait for the other players has a CANCEL pill and a note on the lower screen and no GBA boxes on the upper one (recipe 0341). The receptionist's own dialogue and the save-before-entering question's window stay on the upper screen. Not compiled or played: checked by reading the code, the PC drawing test and the source audit only.
- **Union Room chat window on the lower screen (test)**: the upper screen keeps the Union Room with both players for the whole chat, and what everybody says is on the lower screen in the Poke Ball look: the last three messages in the white note under the keyboard, and a new *Chat* tab that opens the last six (names in red, a join or a leave in grey) in place of the keys, with the page tabs, Delete, Send and Quit still there (recipe 0320). The game's own message window is no longer shown on the upper screen. A mock-up from the real renderer is in [docs/media/online-chat-window.png](docs/media/online-chat-window.png). Not played yet: checked by reading the code, the render test and the source audit only.

### Fixed

- Wireless: a player who leaves a link-up no longer takes the last frame the other side had not read yet with it, so a trade or a battle that ends as one of the two leaves does not lose its last message. The link's wait state is also written to the log with the FIELD line (for a `port.log` when a second console stays at 0 FPS).

## v0.7.0

### Added

- **Online and local wireless play (test)**: the Union Room, the Wireless Club's trades and battles work between two consoles, over the internet or nearby. The game's own wireless library talks to an emulated Wireless Adapter; *Online* goes through a relay (a small server that only passes sealed frames on), *Local* uses the 3DS's own radio. OPTIONS' Settings page has *Multiplayer* (Online or Local) and *Online room* (the relay's public room, or a private room of a 16-digit code, made at random by the NEW key of the keypad and typed by your friends, for playing with them only). A build can carry a relay of its own (`TWIN_RELAY=host:port`); `sdmc:/3ds/twinembers/online.cfg` picks another one or a private code. The releases are built with the author's public relay, `82.70.228.148:47311` (TCP). A full public room sends the console on to the next. Both consoles keep 60 fps while linked; over the internet the link rooms (walking to the trade PC) are as slow as the round trip between the consoles. The internet frames are sealed with ChaCha20-Poly1305 under a key made from the room code (a private room's takes 10000 rounds of PBKDF2 and its name is made from another half of the output, so a six-digit PIN is no longer the only thing between a stranger and the room; a six-digit code of an earlier test build is dropped, and OPTIONS says so; the 64 bytes of key and name take two PBKDF2 blocks, about 2 times the work of the public room's key and 4.9 times for a private one, not yet timed on a console); the code is our own, checked against the RFC test vectors but not reviewed by a cryptographer. How to run a relay: [docs/RELAY-SERVER.md](docs/RELAY-SERVER.md). Checked on a computer and in two Azahar emulators over the internet; the local radio and real consoles are not tested yet.
- **Pokemon to surf on** (Emerald Lens 1.1.1): *More characters to be* also downloads eleven blobs for the player surfing (Lapras, Blastoise, Dewgong, Latias, Ludicolo, Mantine, Pelipper, Pikachu, Tentacruel, Wailmer, Whiscash), and a fourth row on OPTIONS' looks page, *Surf Pokemon*, picks one with a preview of it and its artist (default: FireRed's own). Emerald Lens' head overlay is not used. Checked on a computer only.
- **Five more player looks from Emerald Lens 1.2.0** for the Builder's *More characters to be*, so there are 26 in all: Hilbert, Hilda, Nate and Rosa in HGSS style (by DiegoWT) and a Red RGBY look (by hyo, from Poffin_Case's FireRed/LeafGreen-style overworlds). They are overworld looks: in battle and on the Trainer Card the game's own picture stays. The sheets are pinned at Emerald Lens' commit 67a25e2 by size and SHA-256, like the others; nothing already pinned changed. Emerald Lens 1.2.0 also has two LIBERTY looks (by tebited15, from LibertyTwins) that are **not** included.
- Three more player looks from Emerald Lens 1.1.1 for the Builder's *More characters to be*: Harmony (D/P), Peach (HGSS) and Aang, so there are 21 in all. The sheets are pinned at Emerald Lens' commit 9a97879 by size and SHA-256; a look without a back, front or intro picture keeps FireRed's own.
- **More Nuzlocke and Randomlocke options** (OPTIONS, Nuzlocke section, now two pages). Nuzlocke gets *Set mode*: the battle style is Set while the rules are on, so there is no free switch after a foe faints. Randomlocke moves to its own page and gets *Random for* (both, wild only or trainers only; the starter and gifts follow the wild side) and *Legendaries* (allow them, or never pick a legendary or mythical species). All are off or at their old behaviour by default.

- **Wireless screens on the lower screen (test)**: in the Union Room the lists (what to do with a player, which group to join, the board), the leader's wait (START and CANCEL, with how many players are missing), the trade's choice of a Pokémon (both parties as cards, one tab each) and the chat's keyboard (ABC, abc, symbols and saved phrases, Delete, Send, Quit) are drawn on the lower screen with buttons and chosen with a tap; the game's own windows stay on the upper screen. Checked on a computer only; not yet played on the emulator or a console.

- **Poke Ball style, the only one** (test): a plain red, white pills for what is chosen, dark-red pills for the rest, white notes with a thin dark-red edge, exit keys in white with a dark outline. The Embers look (the red one with sparks) and OPTIONS' *Style* and *Embers* rows are gone; a `style=0` or `embers=` kept by an earlier build is not used. The Bag, the shops, the choices, OPTIONS (its look rows with the look's preview, and the keypad of the private room's code), SAVE, the Trainer Card and the Pokédex (menu, lists, habitats, a Pokémon's page) take the whole lower screen with a dark band between a red upper half and a white note; HOME and the other menus keep their layout in the new colours.

- **Cheats page** (OPTIONS, a fifth section with its own gold page dot; all off until chosen, kept in `settings.cfg`, not in the save): *Sure catch* (every Poke Ball catches), *Shiny odds* (Normal, 1/4096, 1/1024, 1/256, 1/64, 1/16 or Always; a Pokémon you will own is made shiny with that chance, keeping its gender and nature, Unown excepted, and the game's own odds stay), *No encounters* (no random wild encounters in grass, caves, water or Rock Smash; fishing and scripted ones still work), *Through walls* (you pass walls and objects, never the map's edge), *EXP rate* (x1, x2, x4 or x8 for a won battle), *Infinite PP* (your moves never lose PP) and *Always flee* (running away from a wild battle always works). The page's seven rows, the shiny search and the game hooks (recipe 0278) are checked on a computer; the hooks are not built or played yet.

### Changed

- **Upper-screen battle boxes and message box redrawn**: the Pokemon health boxes (yours and the foe's) are white with a black outline, a red cap, red level mark and a red line under the name; the HP bar is a black capsule with ticks at half and a fifth and a striped fill when low, so it reads without its colour; your EXP strip is black with no red in it. The message box is white with black text, a red fillet inside a black line and a red prompt arrow. Checked on a computer (the box code is rendered with the game's own font); not yet on a console.
- **Move to forget and move relearner on the whole lower screen** (Poke Ball style): learning a move with four known and REMEMBER (the Two Island man) now have the Poke Ball look of the Bag and the Pokédex: the question across the red top, the Pokémon on a white card (its picture, level, nickname and the chosen move's PP, power and accuracy), five pills for the moves with the type's badge at their end (the new move and CANCEL dark), the move's description on the white and BACK on the band. The relearner's two scroll arrows are at the top right, and its questions and messages are a white card over the dimmed list with YES and NO as pills. The Poke Ball band no longer has a round button in the middle of it. Checked on a computer only.
- **Naming keyboard and Easy Chat in the Poke Ball look**: the naming keyboard (you, a Pokémon, a box) has the boxes of the name across the top of the red ground, the three tabs with DELETE and OK, the keys as pills (the cursor's white with a red letter) and, under the dark band, the question and its hint with the Pokémon's picture. Easy Chat (the phrase, the group and letter menus, a group's words with their rail and letter strip, and the Yes/No questions) keeps its layout but uses the same pieces: white cards, dark-red pills, a white pill for what is chosen, a pink one for the actions. Checked on a computer only.
- **PC boxes, the trade's cards, the Union Room chat's keyboard and the letter in the Poke Ball look** (whole lower screen): the red ground down to the dark band, the screen's own pieces in the middle (a white card for the box's places and the hand, white and dark-red pills, a white pill for what is chosen, a two-line ring for the cursor) and the note under the band on the white: the box's message or the Pokémon under the cursor with its picture. The letter is a white card with its paper, its name and who wrote it, BACK on the band, and a touch of it closes it as before. The wireless lists and the waiting screen were already in this look. Checked on a computer only.
- **HOME in the Poke Ball look**: the buttons of HOME's layout (BACK, the plate and its turbo chip, the columns of menus, RUN, the X and Y keys) are flat pills with a dark-red edge instead of raised ones, the chosen or lit one white with a red mark, and the X and Y keys keep their red pill with the tab that was blue now white and its letter red. The name of the place in the note under the map sits in the middle of the white (and FLY, the zone's Pokémon and the Pokédex bar with it), and the RUN shoe has yellow where it was red so that it shows on the red pill. BACK, which does nothing on HOME, is gone from it (the menus keep theirs): the plate takes its place and shows the money and the turbo and, while one is in force, the Repel with its steps and bar at the same time (a tap on it opens the panel as before); the region's ribbon is white with a red name, the clock's dial white with red hands, the Repel's bar and the plate's arrow red, the zoom buttons white with a red rim and sign, and the dark band under the map 8 px like the whole-screen views'. The same pills are used by every other screen drawn on HOME's layout in this style (the Union Room's lists, for instance). The map, its frame and the note under it are as they were. Checked on a computer only.
- **Battle move cards in the colour of their type** (Poke Ball style): each of the four cards is the colour of the move's type, with dark words on a light type and cream ones on a dark type, a white pill for the type, and a white edge on the one the cursor is on.

- **Lower screen HOME layout (test)**: on the plain field screen the map now sits in the middle of the lower screen, with POKéDEX, POKéMON, BAG and the trainer card in a column on its left and SAVE, OPTIONS and the X and Y items on its right. A band at the top holds the back key, a plate with your money and the turbo speed, a clock and the running switch; the note under the map keeps the place's name. Every other screen (bag, options, battle, PC...) keeps its layout. Checked on a computer only.
- **Pokemon of the zone on HOME's note** (test): the note under the map shows the Pokemon the zone's tables can give (grass, water, rocks, fishing; the night ones too), up to five, with a question mark while unseen and a small ball once caught; where all are met in water it says so.
- **The menus share HOME's layout** (test): SAVE, OPTIONS, the Bag (and the TM Case, the Berry Pouch, marts and the item PC), the Pokédex, the Trainer Card, the PC boxes, the move to forget and the move relearner, a letter and the field's choices now sit on the same floor as the map, with the top band (back key, plate, clock, running switch), the columns at the sides and a compact note under it. The status plate shows the page of OPTIONS or the place in the Bag's list where it fits. The party, the Summary, the naming keyboard, Easy Chat and the battle keep their full-screen look. Checked on a computer only.
- **Battle menu: the POKÉMON button** (test): its icon is now the party icon of the next Pokémon that can still fight (it bounces like the lead's), so it no longer repeats the Poké Ball of the button beside it. The Pokédex's habitat page (AREA) also sits in the new layout.
- **Status panel on HOME** (test): the plate at the top shows a Repel in force (its icon, the steps left and a bar) or else your money and the turbo speed, and a tap on it opens a panel over the map: the turbo (Off, x2, x3, x4), the three Repels with how many you have (a tap uses one, while none is in force) and your money. Where no wild Pokemon live, after the League the note says the next step of the Sevii postgame and, once the gems are restored, the national Pokedex count out of 386. The hints follow the game's own flags; their wording is a first draft.
- **Visible wilds** (PR #88 by mcl5500): aggressive wilds now run from your lead only when they have 15% of its power or less (before, below 70%), so they chase you far more; chasing land Pokémon may leave the tall grass for plain ground; new wilds appear near you but always just off the screen, and the map keeps alive a symmetric margin of 3 to 4 tiles of objects around the screen.
- **Naming screen, OPTIONS and battle prompts** (PR #88 by mcl5500): the naming keyboard is full width with 9 columns (the German one has the umlauts in the ninth), the OPTIONS page dots show one dot per page, the top screen's battle picture fades out with the rest at the end of a fight and holds the battle while the new Pokédex entry is shown, and the battle's Yes/No questions (the nickname of a caught Pokémon, learning a move, stopping, and the battle's own question box) are answered on the lower screen. Checked on a computer only.

### Removed

- Removed the optional Facets battle backgrounds from both Builders (the desktop app and command line `--battle-backgrounds`, and the web page's switch). The optional HD battle scenes are unchanged. A data pack made earlier with them keeps working.

### Fixed

- Save backup: starting the game again without saving no longer rotates the same save into .prev, so two starts in a row keep the last good save copy.
- Fixed garbled letters on the German wrong-ROM error screen (the console font cannot show UTF-8, so the text is now plain ASCII like the English and Spanish messages).
- Summary: the status badge (PSN, PAR, SLP, FRZ, BRN, FNT) and the bottom bar's status name now show in the Spanish and German builds too; they compared the game's English status code against translated ones.
- Pokedex: Spanish and German builds show height in metres and weight in kilograms (they showed pounds labelled "kg" and feet/inches).
- Summary: while moving a move, one tap on the destination row now swaps it (as the "Tap where to move it." hint says) instead of only moving the cursor there.
- Summary: tapping a page tab (or pressing RIGHT to TRAINER) while a move swap is pending now cancels the swap and still opens that page, instead of needing a second tap.
- Fixed FLY chosen on a Pokemon in the party menu flying with the first Fly-capable Pokemon instead of the one picked (also with FREE HMS).
- Companion follow: the companion no longer appears standing on the water when the player stops surfing; it shows up at the first step taken from land.
- Field Bag: SELECT no longer starts FireRed's invisible item-move mode, which froze the lower screen and ignored touch until A or B.
- The PC's DEPOSIT ITEM Bag now shows only its open pocket on the lower screen, instead of KEY ITEMS and POKé BALLS tabs that did nothing when tapped.
- Desktop Builder: replacing an existing pack no longer asks for room for the new pack twice, so it stops refusing with "drive is full" on cards that have enough space for the backup.
- Desktop builder: ROM and pack paths pasted with Windows "Copy as path" quotes are now accepted instead of failing with WinError 123 or a misleading ".pak" error.
- Desktop Builder: the "More characters to be" option now gives the real number of looks (26) and of files it downloads (241), both read from the looks table instead of a stale "18 looks / about 180 files".
- **Online play**: a sealed frame that the relay (or anyone on the way) sends a second time is no longer delivered twice, and a console whose line to the relay has gone silent for 45 seconds (Wi-Fi lost, a relay that hung) now closes the link by itself so the game can say so, instead of waiting for minutes.
- **The upper screen no longer shows FireRed's keyboard when a Pokémon is given a nickname**: after a catch, a gift or any other naming screen, the upper screen kept the frame it had only once the keyboard was already up, so the frozen picture was FireRed's own naming screen. It now holds the frame from the moment the naming screen is made until it is gone (recipe 0279).
- Fixed: in double battles the FIGHT card and POKEMON button follow the Pokemon that is choosing; the OPTIONS private-room keypad no longer comes back with old digits after leaving; the HOME map follows slow drags when zoomed in; HOME's Repel buttons do nothing while a script or quest-log replay has the field.
- Double battles: a status condition no longer squeezes the player's HP bar to a sliver; the double box shows the status icon without its label so the bar keeps its width.
- Battle: with move details off, the move note now calls a status move (Growl, Thunder Wave, Curse...) a "Status move" instead of "Physical move" or "Special move", matching its card.
- OPTIONS: DAY/NIGHT, HOUR, TYPE MATCHUP and MOVE DETAILS are now kept in settings.cfg, so they no longer go back to their defaults on every start.
- RANDOMLOCKE with RANDOM FOR set to Trainers no longer hides the visible overworld wild Pokemon, since their species are not randomised.
- HOME map: when a region's image fails to build (or is still building), the empty panel no longer answers taps on the hidden region ribbon or zoom buttons.
- Wireless and online play: a partner who leaves the room is now reported to the game at once (no stuck trade or group when a newcomer takes the same seat), and an online.cfg code longer than 64 characters turns internet play off instead of silently joining the public room.
- Field menus that the lower screen does not draw (such as the item storage menu after returning from the Bag) now keep their short grace period on every frame. Before, about half of them flashed up on the top screen at once, because the menu's age was read unsigned.
- Naming keyboard: the cursor stays visible when it stops on an empty cell (such as the end of the "mnopqrs" row), and the port's LEFT wrap now skips empty cells to land on the row's last real key.
- The project web page has the Poke Ball look of the lower screen (plain red, dark-red and white pills, white cards).
- **Leaving the game with an online room open no longer crashes it**: the internet sockets were shut down before the room's own connection was closed, so closing that connection hit a service that was already gone. The room is closed first now.
- **The trade's cards no longer give way to old menus on the lower screen** (online): while the game waited longer than half a second between two reads of the trade menu (a slow link), the lower screen showed the Union Room's old rows ("Join a group", "Lead") and then the trade's own menu, back and forth. The cards now stay up for as long as the trade menu is, rows of an earlier menu are cleared, a tap during the exchange is no longer kept for later, and the trade menu's pointer is cleared when it is freed (recipes 0280 and 0281).
- **The lower screen's wireless pictures no longer blink every other frame** (online): the age of the last read of the trade menu (and of the leader's wait) was worked out unsigned, and on every even frame the stored frame is one ahead of the counter, so the age wrapped to "very old" and the trade's cards (or START and CANCEL) were taken for gone on those frames (recipe 0282).
- After a lost link the leader's wait no longer counts the players of the room that was left: closing the connection now clears its members.
- OPTIONS' page dots: with eight pages the tap zones sat one dot to the right of the dots drawn, so a tap went to the neighbouring page. A host test covers eight pages.
- A console that joins an online room starts its frame counting from nothing even when the seat's previous player never sent a "left".
- The Builder's *More characters to be* leaves out a look's sheet that the game cannot read (a fishing sheet drawn on 44 x 44 frames, for instance) and says so, instead of stopping the whole pack; the look keeps FireRed's own picture for that sheet.
- The PC box's Yes/No card has its icon and its two buttons centred in it (8 px above and below; they sat 4 px low).
- OPTIONS' *Surf Pokemon* row says **No data** when the pack was made without the Builder's surf blobs (*More characters to be*), instead of showing *Default* and ignoring every touch as if it were broken; a pack made with them lists them as before. The choice itself is now covered by a host test.
- In the Poke Ball style the Summary's BACK button (and the arrows of the Bag's and the Pokédex's close buttons) were white on a white pill and could not be read; they take the pill's own ink now.

- HOME's status panel no longer stays open when a battle or a menu starts while it is up. After loading a game with a Repel in force, the plate and the bar read the right kind (before it always read the plain Repel, so a Super or Max Repel showed a full bar).
- The replay at the start of a game ("Previously on your quest", the Quest Log) tinted the map grey but left the player and the NPCs in colour when they use the Gen 4 pictures; their palettes follow the replay's tint now. The pictures of the Pokémon shown in a box (the starter in Oak's lab, for one) are brought from 80 to 64 pixels by the colour that covers most of each pixel, not by dropping every fifth row and column, so their lines are no longer broken.
- A Deoxys in the party or in the battle menu drew the other forme's icon (the Party passes the version's forme; the lower screen asked for the Normal one). Scrolling a list in the new menus no longer blinks: only the floor and the note are redrawn, and the keys and BACK are never shown greyed for a frame. The Pokédex and Bag notes fit their window.
- The Pokédex name, "Máx. Rep." and the Ruby hint on HOME's note and plate drew blank letters (their accents were encoded twice); the small font now also draws accented letters as the letter and a mark when the game's own cell is empty.
- Nuzlocke no longer releases the last Pokémon that can fight when only eggs would stay in the party.
- Eggs no longer gain experience under the EXP. Share options 1 and 2 (before, an egg in the party counted as a receiver, took its cut and could level up).
- The German naming keyboard has its ninth column again, so the full stop and the comma can be typed.
- The naming screen's question is copied up to its own end, so a long Spanish or German title no longer carries stack garbage after it.
- The HOME map's background worker thread is joined at exit before the data and assets shut down, so closing the game while the map is still being built cannot touch freed memory.
- **Packs with an empty file:** the Builder and the game could reject a pack when a payload had size 0 and shared its offset with the next one (the order of equal offsets depended on the file names). No pack made so far has an empty file, so nobody was affected yet.
- **Builder, desktop:** a pack that appeared at the destination while the Builder was working is no longer replaced when overwriting was not confirmed.
- **Web Builder:** a download that hangs ends after 60 seconds, a failing or killed Builder worker (usually for lack of memory on a phone) now shows a message instead of an endless progress bar, and choosing a second ROM while the first is still being checked can no longer leave the first one selected.
- **Easy Chat, A-Z screen:** the letters Y and Z had the same touch codes as the A-Z / Groups button and BACK, so tapping Y took you back to the groups and Z left the screen, and the selection ring of those buttons lit on the letters. They have codes of their own now.
- **Naming screen:** a space you typed was drawn as an empty box in the preview of the name.
- **Save file:** a new save file (a new game, or the copy of an old save the first time) is written beside its name and renamed into place, so a power cut in the middle no longer leaves a short file that the next start refuses for good. The copy of the save kept at each start now keeps the previous copy beside it (`twinembers.sav.bak.prev`), so a session that ended with a bad save does not cost the last good copy.
- **New game, choosing the name:** FireRed's own keyboard no longer shows on the upper screen. Oak's picture stays there while the lower screen's keyboard is used, for the player's and the rival's name. Checked only by reading the code and the host build; not yet run in the game.

## v0.6.0

### Added

- **Visible wild Pokémon (optional, off by default).** OPTIONS, Graphics, page Wilds: wild Pokémon walk in the grass and on the water of the map instead of appearing at random steps. WILD POKEMON sets how many (Off, Few 2, Normal 4, Many 6; an Old 3DS shows at most 2 at once, a New 3DS up to 6), WILD DISPLAY chooses the Pokémon or a silhouette, and AGGRESSIVE sets how many of them notice you and chase (Off, 10%, 20%, 30%, 40%); a much stronger lead makes them flee. The battle starts with the Pokémon you saw (species, level, gender, nature, shininess, or the roamer), and Repel works as it does for step encounters. The game's own step encounters stay where wilds cannot appear (Safari Zone, Randomlocke, no free room on the map). Ideas from PR #83 by mcl5500/Sh3ld0r and the design of Wilds of Hoenn by poooooby; credited, and none of their code is used.
- **Nuzlocke options, version 2.** One wild catch per area, fainted Pokémon released after the battle (announced in the game's message box), a new game clears the areas used, DUPLICATES and SHINY clauses, and LEVEL CAPS, on their own NUZLOCKE page of OPTIONS.
- **RANDOMLOCKE.** Wild and trainer Pokémon become random species, fixed by the save's Trainer ID; the starter in Oak's lab is random too.
- **REUSABLE TMS** (a TM is not used up when it teaches a move) and **FREE HMS** (an HM in the Bag works in the field with no Pokémon that knows it) in OPTIONS.
- **REMEMBER** in the party menu: FireRed's own move relearner, free and from anywhere, now drawn on the lower screen in every step (the move list, the Yes and No questions and the messages).
- **A world map on the lower screen's HOME page** built at run time from your own Region Map art: three zoom levels with + and - buttons, drag to pan, and a ribbon that cycles Kanto and the Sevii Islands. Fly works from the map shown, so Kanto and the Sevii destinations you have visited can be picked from either.
- **Native lower-screen screens for the mail and the Easy Chat**: the letter (with the stationery's name and who wrote it, and a tap on the letter closes it) and the phrase picker (phrase chips, groups, letters, the word list, Yes and No).
- **Pokédex page buttons** AREA and CRY on the entry's card, and an **EXP bar** on the Summary's STATS page.
- **RUN is greyed** when fleeing is impossible (trainer battles), and holding it keeps trying to flee.

### Improved

- **OPTIONS is organised in sections** (Settings, Graphics, Quality of life, Nuzlocke); the page button names the section. Switches have no arrows, each page has a colour edge and the page dots carry the page's name. Texts were shortened to fit their notes, and a test now measures that every label fits in English, Spanish and German.
- **Battle menu:** the lead's type badges in the FIGHT banner, a framed lead ball, crossed-out fainted balls, a colour for each condition, POKEMON showing how many are able, and the active Pokémon centred on its plate. The healthboxes lose the ball on the player's cap.
- **Bag:** the scroll rails are sliders; a tap jumps to where it was pressed and a drag follows the finger, in the field and the battle Bag.
- **Wording:** names of species, items, moves, types and maps, and the English and Spanish interface words, are in proper case like German; the player's name is shown as typed.
- **Shorter messages on the Save screen** that fit their note.
- **Builder and web Builder:** a failed download no longer hangs or reports success, Cancel works during a download and the free-space check is real. The old Ash and Green switch is gone from both Builders (the looks are picked in the game's OPTIONS).

### Fixed

- **Field people and Pokémon that share a picture** (for example the three Bird Keepers of Route 18, or two wilds of one species) were drawn with each other's frame: a walker slid without steps, or a trainer was drawn looking another way than it really looked. Each frame now has its own tiles. Checked on a computer only; it has not been run in the game yet.
- **A reversed Pokémon cry** (Growl, Hyper Voice) that played to its first sample crashed the console with a data abort (issue #87): the block index of the compressed sample was made with a logical shift, so sample -1 asked for an unmapped address. It now uses an arithmetic shift on the 3DS, which reads the same bytes the GBA read through its address mirror; playback of every other sample is unchanged. Checked with a model of the arithmetic and the assembled instruction; not yet run on a console.
- **Visible wilds, lost encounter:** a Pokémon that caught up with the player while they were between two tiles had its encounter thrown away (its wild then waited a second and a half and rested for ten seconds) instead of starting the battle when the step ended. The core now keeps the encounter until the player stands next to it, and drops it only for a reason (another height, a script or menu, it is no longer next to them, a battle already started); two Pokémon arriving together start one battle, and the other settles. Checked on a computer only.
- **Visible wilds, wandering:** a wandering Pokémon's second direction to try was the opposite of its first for south and west, and always the same turn for north and east. It is now a right angle chosen at random, and a wanderer no longer walks back over its last step. Checked on a computer only.
- **Battle Bag, L and R (issue #16):** the shoulder buttons walked the Bag's pockets (Items, Key Items, Poké Balls) under the title "Items", and the lower screen then walked back to Items, so the list jumped. The battle Bag is the Items pocket only (the balls have their own button, the Berry Pouch its BERRIES), so L and R now change no pocket there; the field Bag is unchanged. Checked on a computer only.
- **A battle animation** that moved a sprite through an address read with sign extension (issue #85) now builds the address from two 16-bit halves.
- **The evolution scene:** a B held since before the scene no longer stops the evolution, and the scene uses FireRed's plain background.
- **German text:** a double-encoded u-umlaut in the Summary's and the PC's German text.
- **Party action menu:** with more than 4 actions the menu is drawn in two columns and the D-pad now moves through them (up and down inside a column, left and right between columns). Checked on a computer only.
- **REMEMBER** no longer falls back to the GBA screen on its questions and messages. Checked on a computer only; it has not been run in the game yet.
- **The companion** no longer vanishes and reappears when you cross from one route to the next: what it remembers of the player's way is moved with the map's new coordinates. Warps and doors still hide it until your next step. Checked on a computer only; it has not been run in the game yet.
- **Labels that did not fit** their room on several lower-screen menus.
- **Menus:** the touch state of a closed screen no longer survives into the next one, and an empty Pokédex list is not scrolled.
- **Solar Beam and other moves with their own background:** over an HD battle picture the move's background is stretched to the whole screen above the text box, instead of leaving the painting in a strip above and beside it. Not yet seen in the game.
- **REMEMBER:** long messages no longer wait for A page by page while the lower screen already shows the whole text; the pages turn by themselves.
- **Sunny Day and other moves that light or darken the scene:** the HD battle picture now follows the blend of the scene's own colours, so the strip and the corner the move's picture does not cover are no longer left dark. Checked on a computer only (the colour maths); not yet seen in the game.
- **Battle scene:** the HD battle picture follows the screen's fades, so the end of a battle shows no black silhouettes.
- **Saving:** the save is committed with fsync, and a pack with a truncated back picture, or a follower asked for before the pack opens, no longer breaks the game.
- **Looks:** an HGSS look whose own walk sheet did not download is left out instead of being made from its sibling's.

### Performance

- **No stall at doors.** The day and night camera search was one frame of about 47 ms (Old 3DS) at each door; it now takes 16 frames of about 3 ms.
- **Cheaper lower screen:** fewer redrawn rectangles for the embers, less text work per frame, one Summary read a frame, and cached battle types. The FPS and fast-forward counters and the battle HUD draw runs of pixels, and the pack CRC32 uses a table.
- **The HOME map image** is built on a low-priority worker thread, so changing region no longer slows the game.

### Compatibility

- **German:** a 1-byte alignment fix in the German recipe (ViridianCity_Mart_Items and SayHiToOak), by mcl5500 (PR #84).
- **Settings file:** `settings.cfg` has a 512-byte block and still reads old 256-byte files. An old `visiblewilds=1` reads as Normal.
- **Packs:** build `twinembers.pak` again with the Builder of this release; it is made from your own ROM and no ROM or game data is distributed. The English, Spanish and German games are `twinembers.3dsx`, `twinembers-es.3dsx` and `twinembers-de.3dsx`.

### Interface

- **Sharper START-column icons** (Pokédex, Poké Ball, Bag, Trainer Card, Save, Options) redrawn pixel by pixel at 16x16 with colour ramps, an outline in each icon's own dark tone and a yellow hiker's backpack for the Bag, with a test that every word fits beside its icon in English, Spanish and German.
- **A new look for the lower screen** (the ember look, raised cream cards, flame accents and slate edges) on OPTIONS, HOME, the field and battle Bag, SAVE, the PC box and naming keyboard, the Pokédex, the Trainer Card, the Summary, the move-learn screens, the mail and the battle menus. The top screen's healthboxes and dialog panel match it.

### Known Issues

- **Visible wilds on an Old 3DS:** the frame time with 2 visible wilds has not been measured on a console (`port.log` `wilds:` lines are pending).
- **Visible wilds, edge cases not individually verified:** caves and Viridian Forest, the Pokémon Tower silhouettes, the Safari Zone, Randomlocke (step encounters should stay or come back), save and load with a wild on screen, and crowded maps (Celadon, Saffron) with 6 wilds. The owner played the visible wilds on real hardware and their general operation is correct; the list is in `docs/HARDWARE-ACCEPTANCE.md`, Overworld.
- **The 7 largest follower Pokémon** (Steelix, Lugia, Ho-Oh, Wailord, Kyogre, Groudon, Rayquaza) are drawn at their HeartGold size and cover neighbouring tiles.
- **The shared-picture fix, the party menu D-pad and the native REMEMBER screens** have only been tested on a computer, not yet in the game or on a console.
- **Day and night and the companion** are implemented but still have no per-console result recorded; Old 3DS and 2DS models, long sessions and late-game content are not systematically tested (see `docs/VALIDATION.md`).
- **Real hardware coverage** is narrow: one New 3DS-family console and Azahar. Nothing else listed as unchecked in `docs/HARDWARE-ACCEPTANCE.md` should be taken as working.
- **The Safari Zone sign** still mentions START.
- **Repository CI:** the `source_audit.py --history` step currently fails on historical commits. It is not a game issue and does not change the release files.

## Earlier versions

Older releases and their notes are on the [GitHub releases page](https://github.com/alex61194/twin-embers/releases).
