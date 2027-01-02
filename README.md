<h1 align="center"><img src="docs/media/twin-embers-banner.png" width="600" alt="Twin Embers"></h1>

<p align="center"><a href="https://alex61194.github.io/twin-embers/"><b>&#9654;&nbsp; Official website and web Builder: alex61194.github.io/twin-embers</b></a></p>

<p align="center"><a href="https://github.com/alex61194/twin-embers/releases">Releases</a> · <a href="CHANGELOG.md">Changelog</a> · <a href="docs/">Documentation</a> · <a href="docs/BUILDING.md">Build from source</a> · <a href="https://github.com/alex61194/twin-embers/issues">Report a bug</a></p>

<p align="center"><sub>Logo by <b>@xsh3d0r_</b> (Discord)</sub></p>

Pokémon FireRed, rebuilt to use both screens of a Nintendo 3DS.

Most of the work in this project comes down to one question: what should the second screen *do* in a game that was designed for one? The answer here is that the top screen stops being a postage stamp and the bottom screen stops being dead weight. Kanto fills the full 400 × 240 panel above, and everything you used to dig through the START menu for now sits under your thumb below.

It is a native ARM11 program, not a GBA emulator wrapped in a launcher. It has no ROM inside it and never will; you bring your own cartridge dump and a small Windows tool turns it into the data file the game reads at startup.

<img src="docs/media/02-night-cerulean.png" width="400" alt="Cerulean City at night, lit windows on the top screen and the ember touch menu underneath">

---

## The short version

- **Platform:** Nintendo 3DS / 2DS family through Homebrew Launcher, or from the HOME Menu with the optional shortcut (Luma3DS).
- **Game:** Pokémon FireRed, USA, Revision 0, Pokémon Edición Rojo Fuego, Spain, Revision 0 (the Spanish game), Pokémon Feuerrote Edition, Germany, Revision 0 (the German game), or Pokémon Version Rouge Feu, France, Revision 0 (the French game). Nothing else is accepted.
- **You provide:** your own ROM dump, an SD card, a Windows PC for a one-time setup step.
- **You get:** a wide overworld that follows the 3DS clock from day to night, a touch-driven lower screen, native battles with optional HeartGold sprites, LeafGreen's exclusives and night-time Pokémon in the wild, optional visible wild Pokémon, Nuzlocke and Randomlocke options, turbo, and a save file that lives next to the game.
- **Status:** alpha (v0.8.0). Author-tested on a New 3DS-family console and in the Azahar emulator. Other models are untested. Online play is a **test** feature: checked on a computer and in two Azahar emulators, not yet on two real consoles.

---

## What's new

**In v0.8.0 (most of it has not been played in the game yet; the [CHANGELOG](CHANGELOG.md) says what was checked):**

- **Shiny Pokémon in their own colours** on the map, in the menus and in the boxes. Make your pack again with the Builder to get them.
- **The companion answers.** Press A facing it and a message says how it is.
- **Street lamps at night** in the seven fenced cities.
- **Text speed: Instant**, and the Mystic and Aurora Tickets (Lugia, Ho-Oh, Deoxys) once you have beaten the League.
- **More of the game on the lower screen:** the counter's lists, the choices of shops and prize lists, HEAL's question and long texts.
- **Fixes:** the wireless link and online rooms at full speed, the Union Room's exit, the intro on the whole 400x240 screen, a review of every dialogue in the four languages and of the whole code.

**In v0.7.1 (most of it has not been played in the game yet; the [CHANGELOG](CHANGELOG.md) says what was checked):**

- **Twin Embers in French**, by andyst-dev. `twinembers-fr.3dsx` is the French game, built from your own Pokémon Version Rouge Feu (France). Every Builder takes the French ROM, and the HOME Menu shortcut starts the French game too.
- **More of online play on the lower screen (test).** The whole trade, the Union Room's messages and chat, the other player's Trainer Card and the Cable Club are drawn below, while the upper screen keeps the room with both players.
- **Your save as a card.** The main menu shows your name, play time, Pokédex, place, badges and team on the upper screen.
- **Battle pictures for Hilbert, Hilda, Nate and Rosa** (Emerald Lens 1.3.1): make your pack again with *More characters to be* to get them.
- **Safari Zone:** RETIRE is on the lower screen.
- **Wireless:** a player who leaves no longer takes the link's last message with them.

**In v0.7.0 (online play and the Poke Ball look; what was and was not tested is in the [CHANGELOG](CHANGELOG.md)):**

- **Online play (test).** The Union Room and the Wireless Club (trades, battles, chat) work between consoles over the internet, through a relay that only passes sealed frames on, or nearby with the 3DS radio. OPTIONS, Settings: *Multiplayer* (Online or Local) and *Online room* (the public room, or a private room of a 16-digit code for playing with your friends only). See [Playing online](#playing-online-test).
- **Wireless screens on the lower screen.** The Union Room lists, the trade's choice of a Pokémon and the chat keyboard are drawn on the lower screen; the trade itself plays on the upper one.
- **The Poke Ball look on the lower screen.** A plain red with white and dark-red pills and white notes under a dark band. The Bag, shops, choices, OPTIONS, SAVE, the Trainer Card, the Pokédex, the PC boxes, the naming keyboard and the move screens use the whole lower screen; HOME keeps the map in the middle. (The earlier Embers look, with its sparks, is no longer offered.)
- **HOME, rebuilt.** The map sits in the middle of the lower screen with the menu in columns on both sides; the menus share that layout.

**In v0.6.0:**

- **Visible wild Pokémon (optional, off by default).** OPTIONS, Graphics, page Wilds: wild Pokémon walk in the grass and on the water of the map, up to 2 on an Old 3DS and up to 6 on a New 3DS, with a silhouette option and a setting for how many notice you and chase. The battle starts with the one you saw. Ideas from PR #83 by mcl5500/Sh3ld0r and the design of Wilds of Hoenn by poooooby, both credited. The owner played it on real hardware and its general operation is correct; the individual edge cases are still unverified. Details in [QUALITY-OF-LIFE.md](docs/QUALITY-OF-LIFE.md).
- **Nuzlocke v2 and Randomlocke.** One catch per area, DUPLICATES and SHINY clauses, LEVEL CAPS, and wild and trainer Pokémon of random species fixed by your Trainer ID. Also **REUSABLE TMS**, **FREE HMS** and **REMEMBER** (the move relearner) in the party menu, and a **Cheats** page in OPTIONS (sure catch, shiny odds, no random encounters, walking through walls, an EXP rate, infinite PP and always being able to flee), all off until you choose them.
- **A new lower-screen look.** OPTIONS in sections, HOME, the Bag, SAVE, the PC, the Pokédex, the Trainer Card, the Summary and the battle menus are redrawn in the ember look, with a native mail screen and Easy Chat on the lower screen.
- **A better HOME map.** A world map built from your own Region Map art, with zoom, drag and a ribbon that cycles Kanto and the Sevii Islands; Fly works across them.
- **Smoother.** No stall at doors from the day and night camera search, a cheaper lower screen and a HOME map that no longer slows the game when you change region.
- **Fixes:** people and Pokémon that share a picture on screen (the Bird Keepers of Route 18) no longer borrow each other's frame (tested on a computer only, not yet in the game), a battle animation address, a German recipe alignment fix by mcl5500 (PR #84), and the evolution scene.

The full list, with the known issues, is in the [CHANGELOG](CHANGELOG.md).

**In v0.5.2:**

- **Choose who you are.** A new Builder option, *More characters to be*, adds 26 looks for you, for Leaf and for your rival (Ash in four versions, Gary, Silver, Gold, Brendan, May, Green, Kris, Harmony, Peach, Aang, Hilbert, Hilda, Nate, Rosa, Red RGBY), from [Emerald Lens](https://github.com/ElvieBlooms/emerald_lens) by its artists, used with its author's permission. In OPTIONS, page 3, RED LOOK, LEAF LOOK and RIVAL LOOK change the map sprite, your back in battle, the trainer card, the intro picture and the map icon at once, with a preview card (the walking picture, the name and the artists) under the rows. The default stays FireRed's Red and Leaf.
- **EXP SHARE** in OPTIONS (OFF, HALF, FULL), **IV, EV and Hidden Power** on the Summary's STATS page, and **HEAL** in the party menu (heal the whole party anywhere for 250 per badge plus one).
- **Accuracy on the battle move cards**, beside the PP (the PP pips are now five).
- **HD battle scenes**, a new Builder option: painted scenes that fill the top screen, by Bentley734 ([HD Dynamic Battlefields](https://github.com/Bentley734/HD-Dynamic-Battlefields)), used with his permission and reduced for the 3DS (125 files, about 13 MB).
- **German:** modern capitalisation in the game's text, by mcl5500, and the options page in Title Case.

**In v0.5.1:**

- **Twin Embers in German.** `twinembers-de.3dsx` is the German game, built from your own Pokémon Feuerrote Edition (Germany), with the lower screen's words translated (thanks to mcl5500). The web Builder has an EN/ES/DE selector.
- **A Pokémon that follows you.** The COMPANION option makes your first Pokémon walk behind you on the map, as in HeartGold (all 386, a new Builder option), or lets you play as it.
- **Quick ball.** In a wild battle a fourth button throws a ball at once; its arrows, a swipe or SELECT change the ball. The battle Bag shows your items only, with BERRIES for the Berry Pouch.
- **REPEL AGAIN**, an option that offers another Repel when one wears off, and **TMs and HMs in one press** when a Pokémon already knows four moves.
- **Battle transitions as FireRed draws them** (the cave's wipe, the big Poké Ball, the swirl, the slices, the ripples), and still move backgrounds such as Solar Beam's fill the screen.
- **Spanish:** "salvaje" and "enemigo" after the Pokémon's name, as in the Spanish game.

**In v0.5.0:**

- **Twin Embers in Spanish.** `twinembers-es.3dsx` is the whole game in Spanish: every text, name and picture comes from your own Pokémon Edición Rojo Fuego (Spain), and the lower screen's own words are translated. Build its pack from the Spanish ROM with any Builder; each `.3dsx` only takes the pack made from its own language's ROM.
- **The web Builder in Spanish**, with an EN/ES selector. It takes either ROM and offers the matching game.
- **A new battle look, if you want it.** Battles are drawn at 1.5 times the GBA's size and without blur, with new healthboxes drawn by the port (in wild battles a Poké Ball in the foe's, red once you own the species, a star for a shiny, your HP numbers and an EXP bar, the Safari Zone's balls left), a new message box, and the trainers you battle shown with HeartGold's pictures.
- **New battle backgrounds, as an option** (removed since: the Builders no longer offer this set; the optional HD battle scenes remain). Fourteen hand-drawn scenes (grass, forest, beach, sea, lake, mountain, cave, lab, gym, space...) replaced FireRed's twenty settings.
- **New people on the map, as an option.** Seventy-four characters (townsfolk, trainers, gym leaders, Team Rocket, nurses, Professor Oak...) redrawn in a DS style, with 15 colours each. The rival keeps FireRed's pictures.
- **You as Ash and Green, as an option.** Red becomes Ash and Leaf becomes Green, in HGSS style: walking, running, cycling, surfing, fishing and using a move on the map, your back in battle, your picture on the trainer card and in the Hall of Fame, the new-game intro, the map icon, riding the bird in Fly and your reflection in water.
- **Four separate choices in every Builder** (the desktop app, the command line and the web page): HeartGold sprites, new people, new battle backgrounds (since removed) and Ash and Green. Each downloads only what you pick.
- **The lower screen** draws accented letters and Ñ in item names and descriptions, and the running switch shows the battle menu's RUN shoe.
- **Naming a caught Pokémon** keeps the battle on the upper screen, and the D-pad moves through the lower keyboard's tabs, DELETE and OK in the order they are drawn.
- **Fixes:** a Rare Candy that makes a Pokémon evolve no longer freezes, the end of an in-game trade no longer crashes, quitting the slot machine in the Game Corner no longer crashes, and, with the HeartGold-style backs, yours no longer changes picture as it leaves the screen after the ball is thrown. The evolution scene is drawn like a battle.

**In v0.4.1:**

- **Rare Candy level ups on the lower screen:** a card with the new stats and what each one gained, instead of FireRed's two stat windows on the upper screen.
- **HeartGold sprites stay where they belong:** the trainer in the Pokédex size comparison, the rival trainer at the end of a battle and the caught Pokémon's Pokédex page no longer show the wrong picture or colours.
- **The intro at native resolution, as the GBA shows it:** no repeated stripes above and below the scenes, PRESS START back at Charizard's middle, and the title's flames across the whole screen.
- **Naming a Pokémon** uses only the lower screen's keyboard, and **the Town Map** opens the lower screen's map, as Fly does.

**In v0.4.0:**

- **HeartGold sprites, if you want them.** Both Builders can add Pokémon HeartGold's battle sprites and menu icons to the pack, downloaded from [pret/pokeheartgold](https://github.com/pret/pokeheartgold) and checked file by file. They show 1:1 in battle, in the Summary, the Pokédex, the party, the PC, the Hall of Fame and the credits, with Unown's letters, Castform's weather forms and Spinda's own spots. The trainers you battle get HeartGold's pictures too, gym leaders, your rival and Red included, and your own back in battle is a fan-made HeartGold-style Red or Leaf with FireRed's throwing animation. Without them the game keeps FireRed's art.
- **The credits no longer freeze** after the Champion, when the scene reaches Charizard.
- **The Pokédex list header** no longer runs KANTO or NATIONAL into the SEEN and OWNED counts once they reach three digits.
- **A web Builder** that makes the pack in the browser, and a UniStore to install the game from Universal-Updater on the console.

**In v0.3.0:**

- **Most menus on the lower screen.** The PC boxes and its menus, the item PC, the mailbox, the Hall of Fame, the Fame Checker, Teachy TV, mail and field choices all show below while the top screen keeps the field.
- **Touch everywhere.** Party in two columns with ABLE / NOT ABLE pills when teaching a move, direct taps on Pokédex rows and PC cells, lists that scroll by dragging.
- **Day and night on the GPU,** with a time-of-day option (CLOCK / FIXED / OFF and any half hour) and windows that bloom at night.
- **Faster on the Old 3DS,** with a lower screen that only redraws what changed.

The [release notes](https://github.com/alex61194/twin-embers/releases) list everything, including the stability and real-hardware fixes.

<img src="docs/media/03-day-night-off.png" width="300" alt="DAY/NIGHT turned off, next to the option that controls it"> <img src="docs/media/04-night-saffron.png" width="300" alt="Saffron City at night, with the touch map of Kanto">

---

## A tour of the two screens

### Walking around

The overworld is drawn at the 3DS's native top-screen size instead of the GBA's 240 × 160, so you see more of every town and route before you reach its edge. Beyond a map's edge the game draws its own border, as on the GBA.

The lower screen is **PokéTouch**, a home screen with a touch Town Map and a column of buttons for the Pokédex, your party, Bag, Trainer Card, saving and options. Tapping a button opens that screen directly, and tapping another switches straight to it. Tapping a place on the map twice flies there once you can use FLY. X and Y hold your registered item and the Bicycle. The original START menu is no longer needed.

<img src="docs/media/01-title.png" width="300" alt="Title screen"> <img src="docs/media/05-night-recap.png" width="300" alt="The Previously on your quest recap at night, with the touch map below">

### Fighting

Battle commands move to the touch screen: a large FIGHT button with BAG, POKéMON and RUN below it, and the party's Poké Balls along the top. Picking FIGHT shows the moves as a 2 × 2 grid of cards with their type, power, accuracy and remaining PP, and a note describing the selected move, so you can choose without remembering the numbers. In a single battle each damaging move also shows how it hits the foe's types (NOT VERY, SUPER and so on). A tap also continues a battle message that waits for A.

<img src="docs/media/06-battle-intro.png" width="300" alt="A shiny Charizard in its HeartGold sprite, with FIGHT, BAG, POKéMON and RUN below"> <img src="docs/media/07-battle-action.png" width="300" alt="Latios against a wild Spearow: FIGHT with the lead Pokémon, BAG, Poké Ball, POKéMON and RUN cards below">

<img src="docs/media/08-battle-moves.png" width="300" alt="Move cards with type, power, accuracy and PP"> <img src="docs/media/11-battle-party.png" width="300" alt="Switching Pokémon in battle">

The battle Bag keeps its pockets as tabs and shows the selected item large with a USE button, and the Summary opens on the lower screen without leaving the fight.

<img src="docs/media/09-battle-bag.png" width="300" alt="Battle Bag: the selected item shown large with its USE button"> <img src="docs/media/19-battle-summary.png" width="300" alt="A Pokémon's Summary during a battle">

<img src="docs/media/37-battle-bag-berries.png" width="300" alt="The battle Bag on its Berries pocket">

### Looking after your team

The party list, Pokémon Summary and Trainer Card each get a full lower-screen page, and the Bag and Pokédex open beside the button column. PC storage is touch-driven as well, menus included: move, withdraw and deposit by tapping. Saving asks once, with your progress shown next to it.

<img src="docs/media/12-party.png" width="300" alt="Party"> <img src="docs/media/14-pokedex.png" width="300" alt="Pokédex">

<img src="docs/media/32-pokedex-list.png" width="300" alt="Pokédex list with the selected entry beside it"> <img src="docs/media/33-pokedex-habitats.png" width="300" alt="Pokédex, Habitats">

<img src="docs/media/29-summary.png" width="300" alt="A Pokémon's Summary on the lower screen"> <img src="docs/media/30-summary-stats.png" width="300" alt="Summary, Stats page with IVs and EVs">

<img src="docs/media/13-bag.png" width="300" alt="Bag, Items pocket"> <img src="docs/media/22-bag-key-items.png" width="300" alt="Bag, Key Items pocket">

<img src="docs/media/23-bag-balls.png" width="300" alt="Bag, Poké Balls pocket"> <img src="docs/media/24-pallet-town.png" width="300" alt="Entering Pallet Town: the area's name on top while the party stays open below">

<img src="docs/media/20-pc-menu.png" width="300" alt="The PC's menu on the lower screen"> <img src="docs/media/21-pc-box.png" width="300" alt="A PC box, moved by touch">

<img src="docs/media/38-pc-pokemon-menu.png" width="300" alt="The PC's Pokémon menu: withdraw, deposit and move Pokémon or items"> <img src="docs/media/39-pc-items.png" width="300" alt="The PC's item storage: taking an item out, with its description">

<img src="docs/media/40-pc-box-item.png" width="300" alt="A PC box showing the item a Pokémon holds and its description"> <img src="docs/media/41-hall-of-fame.png" width="300" alt="The Hall of Fame on the lower screen">

<img src="docs/media/15-trainer-card.png" width="300" alt="Trainer Card"> <img src="docs/media/16-save.png" width="300" alt="Saving the game">

<img src="docs/media/31-remember.png" width="300" alt="REMEMBER: the move relearner on the lower screen"> <img src="docs/media/34-home-map.png" width="300" alt="HOME: the map of Kanto on the lower screen">

<img src="docs/media/35-home-map-zoom.png" width="300" alt="HOME map zoomed in"> <img src="docs/media/36-home-map-sevii.png" width="300" alt="HOME map: the Sevii Islands">

### Settings

OPTIONS is split into sections (Settings, Graphics, Quality of life, Nuzlocke and Cheats), each with its own pages. Settings holds FireRed's own options plus an on-screen FPS counter; the others hold the port's own: type matchups and move details on the battle cards, the time of day, the optional looks, the visible wild Pokémon, the Nuzlocke rules and the cheats (off until chosen).

<img src="docs/media/17-options-1.png" width="300" alt="Options, Settings: FireRed's own options"> <img src="docs/media/18-options-2.png" width="300" alt="Options, Graphics: frame, FPS counter, day and night, hour and companion">

<img src="docs/media/25-options-looks.png" width="300" alt="Options, Looks: the player's and the rival's look, with a preview and its artist"> <img src="docs/media/26-options-wilds.png" width="300" alt="Options, Wilds: visible wild Pokémon, how they are shown and how many chase you">

<img src="docs/media/27-options-qol.png" width="300" alt="Options, Quality of life: type matchups, move data, REPEL AGAIN, EXP share, reusable TMs and free HMs"> <img src="docs/media/28-options-nuzlocke.png" width="300" alt="Options, Nuzlocke: Nuzlocke, duplicates and shiny clauses, level cap">

<sub>The captures are from v0.6.0 (AzaharPlus, Spanish game, 2026-11-13 and 2026-11-14); the Trainer Card and Save ones were taken before the new START-column icons and only have those icons replaced by the current ones. All images are real captures from Azahar (AzaharPlus) and a New 3DS-family console; the battle, menu and PC screens come from AzaharPlus with the HeartGold sprites in the pack. Native resolutions are 400 × 240 on top and 320 × 240 below. Game artwork belongs to its rightsholders.</sub>

---

## Set it up

Setup is a one-time job of about five minutes. You need three things on the SD card, and only one of them comes from you.

**1. Get the downloads** from the [latest release](https://github.com/alex61194/twin-embers/releases/latest). They are separate files:

- `twinembers.3dsx`, the game itself (English, from the USA ROM), `twinembers-es.3dsx` for the Spanish game (Spanish ROM), `twinembers-de.3dsx` for the German game (German ROM) or `twinembers-fr.3dsx` for the French game (French ROM). The HOME Menu shortcut starts whichever is on the card (the newest when several are).
- `TwinEmbersBuilder.exe`, the Windows tool that makes `twinembers.pak` from your own ROM.
- `TwinEmbers-Forwarder.cia`, optional: a HOME Menu shortcut (see below).
- `SHA256SUMS.txt`, the checksums of the files above; compare them before running anything.

No ROM, game data or `twinembers.pak` is distributed: you build the pack yourself, with the Builder, from your own cartridge dump.

**2. Make the data pack.** Put the SD card in your PC and start the Builder. Choose your FireRed ROM, press **SD folder…** and pick the *root* of the card, then press **Build Data Pack**. The Builder checks the ROM, writes `3ds/twinembers/twinembers.pak` and verifies what it wrote. It needs no internet and no administrator rights.

No Windows PC? The **[web Builder](https://alex61194.github.io/twin-embers/)** does the same in any recent browser, phones included: choose the ROM, press **Build twinembers.pak**, and copy the downloaded file to `3ds/twinembers/`. It runs the same Builder code on your device (Pyodide), writes the same pack byte for byte, and never uploads your ROM. Both Builders can add the optional HeartGold battle sprites, downloaded from GitHub and checked file by file.

**3. Copy the game next to it.** Place `twinembers.3dsx` (or the `-es`, `-de` or `-fr` file of your ROM's language, under its own name) in `3ds/twinembers/`.

Put the card back in the console and launch **Twin Embers** from Homebrew Launcher. The first run creates the save. When you are done the card looks like this:

```text
SD:/3ds/
├── dspfirm.cdc            (needed for sound; most custom firmware already has it)
└── twinembers/
    ├── twinembers.3dsx    you copied this
    ├── twinembers.pak     the Builder made this from your ROM
    └── twinembers.sav     the game creates this
```

### HOME Menu shortcut (optional)

`TwinEmbers-Forwarder.cia` puts a **Twin Embers** icon on the HOME Menu. Install it once with FBI or another CIA installer. It contains no game: it starts `SD:/3ds/twinembers/twinembers.3dsx`, `twinembers-es.3dsx`, `twinembers-de.3dsx` or `twinembers-fr.3dsx` (the newest when several are there), so updating the game only ever means replacing the `.3dsx`. It needs Luma3DS; on a New 3DS it runs the game at 804 MHz with the L2 cache, and on an Old 3DS in the default mode. The Homebrew Launcher entry keeps working as before.

### Install from the 3DS itself (optional)

The game and the forwarder can be downloaded straight to the console; the pack still has to be built from your ROM (above). The QR codes are on the [web Builder page](https://alex61194.github.io/twin-embers/).

- **Universal-Updater**: add the UniStore `https://alex61194.github.io/twin-embers/twinembers.unistore` (Settings → Select UniStore → add, by QR code or typed URL). It installs the game in the language you pick into `SD:/3ds/twinembers/` and, if you pick it, the HOME Menu forwarder. Both always come from the latest release, so installing again updates the game.
- **FBI**: Remote Install → Scan QR Code with the forwarder code, or type `https://github.com/alex61194/twin-embers/releases/latest/download/TwinEmbers-Forwarder.cia`. FBI installs only the CIA; the `.3dsx` still has to reach `SD:/3ds/twinembers/`.

If Windows SmartScreen warns about the Builder, compare its SHA-256 with the one in the release notes before running it. A matching hash proves it is the published file, not that the file is safe; only run what you trust.

### The ROM it accepts

| | English game (`twinembers.3dsx`) | Spanish game (`twinembers-es.3dsx`) | German game (`twinembers-de.3dsx`) | French game (`twinembers-fr.3dsx`) |
|---|---|---|---|---|
| Game | Pokémon FireRed, USA, **Revision 0** | Pokémon Edición Rojo Fuego, Spain, **Revision 0** | Pokémon Feuerrote Edition, Germany, **Revision 0** | Pokémon Version Rouge Feu, France, **Revision 0** |
| Size | 16,777,216 bytes | 16,777,216 bytes | 16,777,216 bytes | 16,777,216 bytes |
| SHA-1 | `41cb23d8dccc8ebd7c649cd8fbb58eeace6e2fdc` | `ab8f6bfe0ccdaf41188cd015c8c74c314d02296a` | `18a3758ceeef2c77b315144be2c3910d6f1f69fe` | `fc663907256f06a3a09e2d6b967bc9af4919f111` |

Revision 1, LeafGreen, other languages (only English, Spanish, German and French), modified ROMs and trimmed dumps are refused. No ROM links are provided here or anywhere in this project.

### Coming from an older version

Copy `twinembers.sav` somewhere safe first. Replace the `.3dsx`, rebuild the pack with the Builder *from the same release* if asked (the old pack is kept until the new one is verified), and leave the save where it is. A save from the earlier `/3ds/pokefirered/` layout is copied across on first launch; the original is not modified.

---

## Using it

| Input | What it does |
|---|---|
| Circle Pad, D-Pad | Move, navigate |
| A / B | Confirm, interact / cancel, and hold B to run once you have the Running Shoes |
| START | Turbo: each press steps 2×, 3×, 4×, back to normal |
| X | Use your registered item |
| Y | Get on or off the Bicycle |
| SELECT | On the field, hands the D-pad to the lower screen and back (X uses the registered item); elsewhere as in the original game |
| L, R | As in the original game; turn the pages and zoom the map while the D-pad is on the lower screen |
| Touch | PokéTouch screens, battle commands, PC storage; a tap also goes on through a field message and the title screens |

Turbo works while exploring and in battle. It skips drawing frames, not game logic, so the game still plays correctly at speed.

---

## Playing online (test)

Online play needs no setup beyond the game when the release you downloaded has its relay built in. The releases use the author's public relay, `82.70.228.148:47311` (TCP; a small server in Marseille, France). Every player needs the **same release and the same language** of `twinembers.3dsx` (and the pack made from the ROM of that language): different builds never meet, on purpose.

1. Put the console on Wi-Fi.
2. OPTIONS, Settings page, *Multiplayer*: **Online** (the default).
3. *Online room*: **Public** puts you in the relay's public room, with whoever else is there. **Private** is for friends: it asks for a 16-digit code on a keypad. Press **NEW** to make one at random and read it to your friends, who choose Private and type the same 16 digits; only people with that code meet in your room.
4. Go to the second floor of a Pokémon Center: the Union Room (Wireless Club) lists the players in your room. Trades and battles are chosen on the lower screen.

*Local* in *Multiplayer* uses the 3DS's own radio to find consoles nearby (not tested yet). For a relay of your own, or one console on another relay, write `sdmc:/3ds/twinembers/online.cfg` with `relay=host:port` (and, for a private room set by hand, `code=...`); how to run a relay is in [docs/RELAY-SERVER.md](docs/RELAY-SERVER.md).

**Mystery Gift** (OPTIONS, QoL page) asks the relay for gifts, a Pokémon or an item each, that you can take once per save; save the game after taking one. A relay hands them out only if its operator gives it a list ([docs/WL-RELAY-PROTOCOL.md](docs/WL-RELAY-PROTOCOL.md), *Mystery Gift*); the public relay has none yet.

What to know:

- The relay is a server run by the author; it can be offline, and its operator sees your console's internet address like any server would. It sees no room codes and no game data, only sealed frames and a hashed room name.
- The **public room's** code is known to everyone, so its frames are sealed but not secret. A **private** room is sealed with its 16-digit code: treat it like a shared password for a game, not for anything that matters (the sealing is our own construction, checked against the standard test vectors but not reviewed by a cryptographer).
- Tested on a computer, in two Azahar emulators over the internet, and between a New 3DS and Azahar over the internet (Union Room, trade picker). **Not yet tested on two real consoles, on an Old 3DS, or with the local radio.** Joining a private room does more work than a public one and may take a few seconds on an Old 3DS (not measured).
- A six-digit private code made with an earlier test build is dropped: OPTIONS says so and the room is the public one until you choose Private again.
- Over the internet the link rooms (walking to the trade PC) are as slow as the round trip between the consoles.

## When something goes wrong

- **Not listed in Homebrew Launcher.** The file must be in `SD:/3ds/twinembers/` with its released name: `twinembers.3dsx`, `twinembers-es.3dsx`, `twinembers-de.3dsx` or `twinembers-fr.3dsx`.
- **"Data pack missing."** In the Builder, press **SD folder…** and choose the root of the card, not the `3ds` folder.
- **Pack does not match the engine.** Rebuild it with the Builder from the same release as the `.3dsx`, and from the ROM of the same language: the Spanish ROM's pack only works with `twinembers-es.3dsx`, the German ROM's with `twinembers-de.3dsx`, the French ROM's with `twinembers-fr.3dsx` and the USA ROM's with `twinembers.3dsx`.
- **"Unsupported ROM."** Check it is FireRed USA, Rojo Fuego Spain, Feuerrote Edition Germany or Version Rouge Feu France, Revision 0, against the SHA-1s above.
- **Builder cannot write.** Free at least 32 MiB and check the card's write-protect switch.
- **No sound.** Look for `SD:/3ds/dspfirm.cdc`.
- **Save error.** The message stays on the lower screen until you press A. Leave the card alone, keep your backup (`twinembers.sav.bak`), and report it.

Known gap: the Safari Zone sign still mentions START.

Each start keeps a copy of your save as `twinembers.sav.bak` in the same folder. To go back to it, copy it over `twinembers.sav` with the game closed.

To report a bug, [open an issue](https://github.com/alex61194/twin-embers/issues) with your console model or emulator, the steps that trigger it and any text the screen showed. Creating an empty `/3ds/twinembers/debug.txt` makes the game write `port.log`. **Never attach a ROM, a pack, a save or any other game data.**

---

## What is verified, and what is not

Automated tests cover the pack format, the Builder, save handling and its failure cases, the rendering paths for the touch screens and the map edge, and the audio mixer. A fresh build is also checked to confirm it embeds no game data.

Real-hardware coverage is narrower. One New 3DS-family console and Azahar have been used to play through a new game to the first rival battle, a Route 1 wild battle, saving, Continue and turbo. The visible wild Pokémon have also been played on real hardware by the project owner, and their general operation is correct; the individual edge cases (Old 3DS frame time, crowded maps, save and load with a wild on screen, caves, Safari Zone) are still listed as pending. Older 3DS and 2DS models, long play sessions and late-game content have not been systematically tested. The [validation notes](docs/VALIDATION.md) and [hardware checklist](docs/HARDWARE-ACCEPTANCE.md) list exactly what has and has not been exercised.

## How it is put together

The pret/pokefirered decompilation is fetched at a pinned commit when you build from source and is patched by small, structured edit recipes kept in `patches/`, so this repository holds the changes and not the upstream code. The 3DS side (`3ds_port/`) supplies the display compositor, input, audio and file access. The game's graphics, sound and data are not compiled in; they are read at runtime from the pack the Builder produces from your ROM.

- [Build the 3DSX from source](docs/BUILDING.md)
- [Windows Builder](builder/README.md)
- [Web Builder and 3DS install codes](docs/WEB-BUILDER.md)
- [Pack format, ABI and saves](docs/TECHNICAL-NOTES.md)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

---

## Who made this, and under what terms

Twin Embers is directed and maintained by [alex61194](https://github.com/alex61194). **A large share of the code, tests and documentation was written with AI assistance** from Claude (Anthropic) and OpenAI Codex, then reviewed and tested by the maintainer; see [AI_DISCLOSURE.md](AI_DISCLOSURE.md). AI assistance does not stand in for the original authors' credit and gives no rights to anyone else's code or to Pokémon material.

Credit where the work is not ours:

- **ZallaxDev and the Pokémon Emerald 3Ds Dual Screen contributors** wrote the MIT-licensed backend, compositor, input and pack components this port builds on. Their notices are preserved in [NOTICE.md](NOTICE.md), [CREDITS.md](CREDITS.md) and [licenses/](licenses/).
- **Bentley734** painted the HD battle scenes the Builder can add ([HD Dynamic Battlefields](https://github.com/Bentley734/HD-Dynamic-Battlefields)), and let us use them in this port. Details in [docs/THIRD-PARTY-ART.md](docs/THIRD-PARTY-ART.md).
- **@xsh3d0r_** (Discord) drew the Twin Embers logo used for this README and the HOME Menu banner.
- **kwak8709** made the HOME Menu forwarder for Twin Embers.
- **[andyst-dev](https://github.com/andyst-dev)** started the French port (PR #91): the French recipe tools in `tools/lang_fr/` and the French touch-screen strings.
- **The [pret/pokeheartgold](https://github.com/pret/pokeheartgold) project and its contributors**, authors of the Pokémon HeartGold decompilation, whose files are where the optional HeartGold battle sprites and menu icons come from. The Builder downloads them from that repository at a pinned commit and nothing from it is stored in this repository or shipped in the release; the artwork itself remains Nintendo, Game Freak and Creatures' work, and pret's repository has no licence of its own.
- **pret/pokefirered contributors** wrote the decompilation. No general redistribution licence for that code was identified, and this project's MIT licence does not cover it.
- **devkitPro, libctru, citro2d, citro3d, GCC/newlib, Python, Tcl/Tk and PyInstaller** keep their own notices ([NOTICE.md](NOTICE.md), [PROVENANCE.md](PROVENANCE.md), [Builder notices](builder/Windows-GUI-THIRD-PARTY.txt)).
- **Pokémon FireRed**, its characters, art, music and trademarks belong to Nintendo, Game Freak, Creatures and The Pokémon Company.

The [port's MIT licence](LICENSE-PORT.md) applies only to original contributions the maintainer owns. Full scope is in [CREDITS.md](CREDITS.md), [PROVENANCE.md](PROVENANCE.md) and [licenses/](licenses/); those notices are not optional.

Twin Embers is an unofficial fan project, not affiliated with or endorsed by any of the companies above. This repository contains no ROM, extracted graphics or audio, data pack or save. The separately downloadable `twinembers.3dsx` does contain compiled code derived from the pret/pokefirered decompilation, whose redistribution rights have not been independently verified; publishing it records the maintainer's decision, not anyone's permission. See the [distribution policy](docs/DISTRIBUTION.md). No licence to the original game or its decompiled code is granted or implied.
