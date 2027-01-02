# Quality-of-life additions

Small changes that make the port easier to use or to debug. Each says what it does, what it does not,
and how it was checked. Nothing here changes the save format.

## Previous session's log

With diagnostics on (`debug.txt`, `log.sync`, `warp.trace` or `tm.trace` on the card), each start moves
the last `port.log` to `port-prev.log` before writing the new one (`3ds_platform_min.c`). Until now the
log was appended to forever, so a crash was buried under later sessions. Only the previous session is
kept. Without diagnostics nothing is written or moved.

NEEDS HARDWARE VALIDATION (a FAT rename on the card).

## Type matchup on the battle's move cards

In a single battle each move card with a damaging move shows how it hits the foe: `x2` (green), `x4` (lime),
`x1/2` or `x1/4` (orange), `x0` (red); the x4 is a brighter lime than the x2. A neutral hit shows nothing. The tag sits between the type badge
and the power.

- It reads FireRed's own `gTypeEffectiveness` (`3ds_type_chart.h`, patch 0118), against the foe's
  current types (`type1`, `type2`), with the table's rules: the entries after its Foresight marker
  apply, a dual type multiplies, and a repeated type counts once.
- Not shown: double battles (which foe a move would hit is not known when choosing), moves without power,
  Hidden Power and Weather Ball (their real type is not the table's).
- Not looked at: abilities (Levitate, Wonder Guard, the absorbing abilities), Foresight and Odor Sleuth,
  and moves with fixed damage. The tag is the type matchup, not a damage prediction.
- It is on for everyone: the OPTIONS screen has no room for another row (seven rows fill it), so an
  on/off setting waits for a second OPTIONS page.

Checked: `tests/type_chart_test.c` (the multiplier on a table laid out like FireRed's, in `verify-host`);
the whole 18 x 18 x 18 space against the real table read from the pinned source, with no difference to
a direct reimplementation of the game's loop; `tools/test_battle_ui.py` (tag colours read back from the
rendered card, incremental redraws equal to full ones, the card's silhouette unchanged where no tag is
drawn); the ARM build links `CtrBattle_MoveMatchup`.

NEEDS HARDWARE VALIDATION (a real battle: the tag against the foe's types, then after a switch).

## LeafGreen's wild Pokémon

The species LeafGreen has in the wild and FireRed does not can be caught here too. FireRed and LeafGreen share
their encounter tables slot for slot, so a slot holding a FireRed-only species gives LeafGreen's species instead
half of the time, at the slot's own level (`3ds_leafgreen.h`, patch 0130):

| FireRed | LeafGreen |
|---|---|
| Ekans, Arbok | Sandshrew, Sandslash |
| Oddish, Gloom | Bellsprout, Weepinbell |
| Psyduck, Golduck | Slowpoke, Slowbro |
| Growlithe | Vulpix |
| Shellder | Staryu |
| Scyther (Safari Zone) | Pinsir |
| Seadra, Weezing | Kingler, Muk |
| Wooper, Murkrow, Qwilfish, Delibird (Sevii Islands) | Marill, Misdreavus, Remoraid, Sneasel |

Two of LeafGreen's slots are not a counterpart of FireRed's and are named by place: Magmar on the Mt. Ember
exterior (the Spearow slots that are Magmar in LeafGreen, levels 38 and 40) and Mantine in the deep water of Tanoby
Ruins and Trainer Tower (the 35-40 Tentacool slot). It covers walking, surfing, Rock Smash, fishing and Sweet Scent.

- Not changed: species both games have at other rates (Krabby/Horsea, the Nidoran, Kakuna/Metapod,
  Koffing/Grimer, Ledyba/Spinarak), Electabuzz and Skarmory (LeafGreen has another species there, not an exclusive),
  the Game Corner prizes and in-game trades (script data), and the Pokédex area map, which shows FireRed's places.
- The table of counterparts is port-authored code in `build/3ds_leafgreen.o`; FireRed's encounter tables still
  come from the pack.

Checked: `tests/leafgreen_test.c` (in `verify-host`); every FireRed/LeafGreen slot difference in the pinned
`wild_encounters.json`; `verify-clean-release` reports 0 embedded bytes.

NEEDS HARDWARE VALIDATION (an encounter of each kind on a route with a counterpart).

## Trade evolutions by level

The Pokémon that evolve by trade also evolve on levelling up from level 40, with no trade (patch 0131): Kadabra,
Machoke, Graveler and Haunter, and the trade-with-item ones, without the item: Poliwhirl (Politoed), Onix (Steelix),
Scyther (Scizor), Seadra (Kingdra), Porygon (Porygon2) and Clamperl (Huntail).

- Holding the trade's item picks that branch: Clamperl with the Deep Sea Scale becomes Gorebyss.
- Slowpoke keeps evolving into Slowbro at 37. Holding a King's Rock when it levels up from 37 makes it Slowking.
- As in a trade, the targets from the second generation wait for the National Pokédex, and the Everstone stops it.
- A trade still evolves them as before. The held item is not used up by the level evolution.

NEEDS HARDWARE VALIDATION (Rare Candy on a level 39 Kadabra; a Slowpoke with a King's Rock).

## Night encounters

From 21:00 to 05:00 on the 3DS clock (the night the day/night tint draws), some wild slots give a night species,
always and at the slot's own level (`3ds_night_wild.h`, patch 0134). The day birds and bugs give way: Pidgey to
Hoothoot (Zubat or Oddish before the National Pokédex), Caterpie to Spinarak (Venonat), Spearow to Murkrow (Zubat),
Fearow and Pidgeotto to Noctowl (Golbat, Venomoth); Mt. Moon has more Clefairy, the Pokémon Tower more Haunter and
Misdreavus, the Pokémon Mansion Gastly and Houndour, Route 8 Gastly, the Lost Cave Misdreavus. With the Super Rod at
night in the waters of Five to Seven Island, Chinchou and Lanturn bite instead of Gyarados and Seadra. In Six Island's
Pattern Bush it goes both ways: Ledyba by day, Spinarak by night.

- Johto species wait for the National Pokédex, as in the Sevii Islands; before it a rule gives its Kanto species or
  leaves the slot alone.
- The LeafGreen half (above) applies after it, so a night Oddish can still be a Bellsprout.
- Eevee's friendship evolutions are on again with the same clock: Espeon by day, Umbreon at night (FireRed left them
  out for want of a clock).
- It follows the clock, not the DAY/NIGHT option, which only switches the tint. The Pokédex area map shows the day.

Checked: `tests/night_wild_test.c` (in `verify-host`); every rule's species is in its map's FireRed slot (pinned
`wild_encounters.json`).

NEEDS HARDWARE VALIDATION (Route 1 at 23:00 and at 12:00; Rare Candy on a friendly Eevee at night).

## "Engine ABI is missing"

The 3DSX reads `romfs:/engine/abi.bin` first. Two causes look the same on screen, so the message now
tells them apart (`3ds_data.c`): `romfsInit` failed (the file was not started as the 3DSX it is, for
example from another folder or under another name, or by a loader that does not pass its RomFS), which
shows the error code and where to start it; or the RomFS opened but has no `engine/abi.bin` (a 3DSX
built without its RomFS), which says to download it again or build with
`make CLEAN_RELEASE=1 verify-game-3dsx`. The result of `romfsInit` is also in `port.log`.

## Player's PC, WITHDRAW ITEM froze with a black top screen

Reported on the QoL build: PC of the player's room (or a Pokemon Center), PLAYER'S PC, WITHDRAW ITEM:
the top screen went black and the bottom stayed blank, with the FPS counter still shown.

Cause (read in `src/item_pc.c`): `ItemPc_RunSetup` is a `while (1)` loop of setup steps, and the step
`ItemPc_LoadGraphics` waits for a queued graphics copy (`FreeTempTileDataBuffersIfPossible`) that only
the DMA manager finishes, at a VBlank. On the GBA that interrupt runs inside the loop; on the ARM11 it
runs after the callback returns, so the loop spun forever. It is the same defect already fixed for the
mailbox (patch 0102) and the Berry Pouch (patch 0062); the Item PC had not been covered.

Fix: patch 0119 makes the loop return while a copy is queued (`WaitDma3Request(-1) == -1`), so the VBlank
runs and the next call continues. Checked: `tools/test_item_pc_wait.py` runs the production yield text
from the recipe against a stalled copy (the unpatched loop never returns: it times out; the patched one
returns each time and finishes once the copy completes; the GBA build is unchanged) and is in CI; the
ARM build links. NOT reproduced in an emulator or on a console: NEEDS HARDWARE VALIDATION (open the
player's PC, WITHDRAW ITEM, withdraw and leave, also from a Pokemon Center).

## The touch screen's ember look

(History: this was the lower screen's look until 0.7.0. Since then the Poke Ball style is the only one: OPTIONS has no STYLE or EMBERS row, and the sparks are not drawn. The code below still draws pieces the Poke Ball style reuses.)

The lower screen's field menus wear the owner's modern design (DS/3DS-era raised buttons on a red ember
backdrop, from the mockups the owner approved): the START column as cream buttons with an icon
and FireRed's lettering (amber and glowing for the screen shown), the X and Y tiles with their badge, RUN
with a switch, the GBA picture and the HOME map in a slate frame, the bar as a note card with BACK (violet)
and PAGE beside it, OPTIONS as raised rows with the value in a pill (a switch for ON/OFF) and SAVE as a card
with YES and NO. The battle Summary keeps its layout on the same backdrop. The battle screens are unchanged.

- The art is the port's own: `tools/make_ember_skin.py` draws the backdrop and the six column icons
  (`ember_skin*.h`); the BAG icon is the port's battle Bag reduced. The Poke Ball style's icons are
  `ball_icons.h`, drawn by `tools/make_ball_icons.py`. The text is FireRed's font at run time.
- Embers rise slowly over the backdrop (about twenty sparks, `3ds_touch_skin_impl.h`): one step a frame,
  drawn only on pixels that show the backdrop, so they pass behind every button and never over the GBA
  picture; each spark puts back what it painted. OPTIONS, page 2, EMBERS: OFF, LOW or HIGH, shown side
  by side with the chosen one lit (a touch picks one; Left and Right step through them). LOW keeps 7 of
  the sparks and moves them once every 3 frames, as fast as before. The default is HIGH on a New 3DS and
  LOW on an Old 3DS; once the player picks a level it is kept in `sdmc:/3ds/twinembers/settings.cfg`
  (`embers=0..2`), not in the game save.
- The old artwork skin (`poketouch_skin*.h`, `tools/make_touch_skin.py`) is removed.

Checked: `tests/poketouch_render_test.c` (new hit geometry, every incremental redraw equal to a full one);
`tests/poketouch_options_test.c` (the EMBERS row, its default and its values); the ARM build links.
NEEDS VALIDATION in Azahar and on a console (each field menu, SAVE, OPTIONS, the embers' cost per frame).

## Day and night on the outdoor field

On outdoor maps (FireRed's town and route map types) the map and its sprites take the colour of the hour
of the 3DS clock: night from 21:00 to 05:00, dawn at 06:30, plain day from 09:00 to 17:30 and dusk at
19:00, blended second by second in between (`3ds_day_night.h`; the hours follow Merrp's day/night system
for pokeemerald, the colours are the port's own). Indoors, in caves, in battle and in every menu nothing
changes. OPTIONS, page 2, DAY/NIGHT: CLOCK (the default), FIXED or OFF; FIXED shows the hour of the HOUR row below it, any half hour from 00:00 to 23:30 (touching or stepping HOUR from CLOCK switches to FIXED), and it also decides the night's wild Pokémon and Espeon/Umbreon; like the other page-2 options it is not
kept in the save and is CLOCK again after a restart.

- It is coloured, not played: the compositor shades each colour as it turns the palette into texels
  (`3ds_video.c`, `DayNightTexel`), for the map's palettes 0-12 and the sprite palettes. The game's
  palettes in RAM, the weather, the fades and the save are untouched. Palettes 13-15 (text boxes, the
  map-name popup, the menus) keep their colours. A change of tint (in steps of 16 seconds) re-converts
  the palettes once and the tile cache refreshes through the palette versions it already uses.
- Lit windows: at night, the glass of the windows listed per tileset in `3ds_day_night_lights.h`
  (`tile | palette << 12`) takes a warm lamp colour instead of the shade, fading in from dusk. Only the
  glass pixels of those tiles (light blue, `CtrDayNight_Glass`) are lit; frames and sills stay dark. The
  list is by tile, not by colour, because the Poke Mart roof uses the same blues as the windows and must
  stay dark. Glass that is not light blue (Lavender's grey panes, the Pokemon Tower's and the Pewter
  Museum's dark ones, Silph Co.'s bands, the Cinnabar Lab's white panes) is listed with
  `CTR_LIGHT_GLASS(entry, mask)`: the mask names the colour indices that are glass in that tile. Not lit:
  the Bike Shop skylight and the Pokemon Mansion.
- Not every window is lit all night: Pokemon Centers, Marts, Gyms and the route gatehouses
  (`CTR_LIGHT_PUBLIC`) are, the houses keep their own hours (`CtrDayNight_WindowOn`): on between 18:30
  and 20:00, off one by one between 21:45 and 02:15, about one in eight on all night, about a third on
  again from 05:00. The hours come from a hash of where the window stands on the map, so a window keeps
  them every night and walking past does not make them flicker. A window is the run of window tiles whose
  glass comes within 3 pixels of their shared edge (so panes split by a mullion, and the two halves of a
  glass door, still meet), so it switches as a whole.
- Where the tilemap stands on the map: `field_camera.c` keeps its tile offset to itself, so the bridge finds
  it by matching the tilemap buffers against the map's metatiles in view (`UpdateCamera`), then only checks
  it each frame; twice the camera position minus the offset stays the same while walking. Until it is
  found every listed window is lit.
- Lit windows bloom (`DrawDayNightGlow`): each lit tile has a 24x24 glow texture, its glass pixels blurred (`GlowSlot`,
  kept by the tile's 64-bit glass mask), added over the priority-2 backgrounds before that priority's sprites and
  only on the layers the current window shows (so not through an exit wipe). The light hugs the panes and fades
  within a few pixels: no shape of its own, nothing painted on walls, doors or steps.
- The night itself is a moonlit grade (`CtrDayNight_Moon`: a quarter of the way to grey, gamma 1.3, a
  blue multiply) that the hour's multiply goes over to as the night deepens, so dusk stays warm.
- Where: `3ds_game_bridge.c` asks for it each frame only while the field's own main callback runs
  (`CB1_Overworld`), outside a battle, on map types 1, 2, 3 and 6, passing the light lists of the map's
  primary and secondary tilesets. No game patch.
- Street lamps (`3ds_street_lamps.h`, `3ds_street_lamps_impl.h`): 77 in seven cities (Viridian, Pewter, Cerulean,
  Vermilion, Celadon, Fuchsia, Saffron). FireRed's maps have no lamps, so these are the port's own: wrought iron
  lanterns on open ground, away from fences, doors, signs and people. They are solid (recipe 0405) and close no way; the
  save and the maps are untouched. By day they are off; they light with the windows, with a halo and a pool of light on
  the ground. You walk in front of the post and behind the head. With DAY/NIGHT off there are none, and nothing blocks.
- The two beacons of Vermilion's harbour are lit all night, with the same light around them.
- Checked: `tests/street_lamps_test.c`, `tools/test_street_lamps.py` (every place against the maps). NEEDS VALIDATION in
  the game: the lamps while walking, at a city's edge, under the 3D slider, and the frame rate on an Old 3DS.
- Not yet: fireflies and other night effects.

Checked: `tests/day_night_test.c` (in `verify-host`: the day is exactly white, the keys land at their hours,
no hour is darker than the night, no channel moves more than one step per second, the day wraps; the
shade never raises a colour's luma and the night is the moonlit grade, dusk stays warm, the lamp is full at
night and off by day, glass is told from sill, wall and grass; the windows' hours: none at noon, all at
21:00, fewer through the night, some all night and some at dawn; the light tables are valid tiles with no
duplicates, no Mart roof tile, and only General's non-house buildings public); `tests/poketouch_options_test.c`
(the DAY/NIGHT row, its default and its two values); the ARM build links (host and build checks, not game runs). Implemented; the README's screenshots show it working. No per-device
result is recorded in this repository, so still to check on a console: outdoors at night with the clock set, entering a house, a
battle, a door fade, 3D on.

## Companion

The COMPANION option (recipe 0224) makes the first Pokémon of the party walk behind the player on the map, with the pack's
HeartGold follower pictures (all 386, the Builder's follower option), or lets the player play as it. Implemented. Checked on a
computer: the Builder's follower data (`builder/tests/test_gen4_sprites.py`) and the game side's guards for a follower asked
before the pack opens or read from a truncated file. No hardware result is recorded in this repository; the companion's local id
(0xF7) is kept apart from the visible wilds by their own tests.

Recipe 0391 reviewed it: it jumps ledges (it waits before one until the player leaves the tile they landed on), walks faster than the player
while it is behind, moves in place at rest, shows its shiny colours (`graphics/gen4/follower/shiny.bin`, made by the Builder; a pack
without it shows the normal ones), and turns and cries when the player presses A facing it and nothing else is there. It is left out of
the game's "what stands on this tile" question, gives its object event to a person of the map when all 16 are taken, is absent from
the link rooms and is not written in the save. The decisions are in `3ds_port/include/3ds_follower_trail.h`, run by
`3ds_port/tests/follower_trail_test.c`; the glue is checked by `tools/test_companion_recipe.py`. Not yet played.

Recipe 0410 gives it something to say. A on it opens a message box (the player is held until it closes, as with a person): a status
condition first, then a quarter of its HP or less, else its friendship: below 50 wary, below 120 calm, below 180 friendly, below 220
happy, then devoted; it smiles from 120. The choice is in `3ds_port/include/3ds_follower_mood.h`, run by `3ds_port/tests/follower_mood_test.c`;
the 27 messages in each of the four languages are in `src/data/ctr_companion_moods.h` of the recipe. Not yet played.

## Visible wild Pokémon

Optional wild Pokémon seen walking in the grass and on the water of the overworld, one system for all of them
(`patches/pokefirered/0249` and `0250`, the rules in `3ds_port/src/3ds_wilds_core.c`; the full design is in
`docs/overworld-wilds-research.md`, section 8). It combines our earlier visible-wilds work with the ideas of PR #83 by
**mcl5500/Sh3ld0r** (MIT: silhouettes, the "!" alert with `SE_PIN`, water wilds, roamers, the Pokémon kept into the battle,
configurable aggression) and the design of **Wilds of Hoenn** by **poooooby**; the PR's code was not imported.

- OPTIONS, Graphics, page **Wilds**: **WILD POKEMON** (Off / Few 2 / Normal 4 / Many 6), **WILD DISPLAY** (Pokemon / Silhouette) and
  **AGGRESSIVE** (Off / Rare 10% / Low 20% / Moderate 30% / High 40% of the wilds). Kept in `settings.cfg` as `visiblewilds` (the
  density; an old file's lone `visiblewilds=1` reads as Normal), `wildsil` and `wildaggro`. All off by default: nothing changes.
- An Old 3DS shows at most 2 at once whatever the density; a New 3DS up to 6. Four of FireRed's 16 object events always stay free
  and wilds are removed when fewer are, so the map's own NPCs are never displaced.
- The battle starts with the Pokémon that was seen (species, level, gender, nature, shininess, or the roamer); Repel works as for
  a step encounter. Aggressive ones notice you within 4 tiles ("!"), then chase; a much stronger lead makes them flee instead. Calm
  ones only flee from a much stronger lead.
- The game's step encounters give way only where wilds can really appear; everywhere else (Safari Zone, Randomlocke, maps with no
  picture for any species, no free object events) they stay. Turning the option off gives FireRed's encounters back at the next
  step, even before any wild appeared; where no wild can find a place to appear (a few seconds of failed attempts) the original
  encounters come back until one can, and the system keeps trying (every second or so). Wilds on the water with Surf and in caves stay when the system
  can operate; fishing, Rock Smash and Sweet Scent are unchanged. A game saved with a wild on screen and loaded again leaves no
  stray wild behind. Sprites are the pack's HeartGold follower set; silhouettes are drawn by
  one GPU combiner pass, also forced in the Pokémon Tower without the Silph Scope.

Checked: `3ds_port/tests/wilds_core_test.c`, `wilds_settings_test.c`, `settings_test.c`, `poketouch_options_test.c`,
`battle_gen4_test.c` (in `verify-host`), the render test's measured fit of the three rows in EN/ES/DE, `tools/test_option_labels.py`;
the recipe chain applies from a pristine tree and the three game files compile with the game's flags (host and build checks, not game runs). Implemented and not under
development any more. The owner played it on real hardware and its general operation is correct (2026-11-13). The individual
cases listed in section 8 of the design document ("Validation status") are still to be checked one by one; none is recorded as
done.

## Cheats (OPTIONS, last page)

A page of seven switches, off until chosen and kept in `settings.cfg` as `cheatN=value` (N is 0 to 6, a value of 0 is not written), so they follow the console and
never touch the save. Each asks one accessor of `3ds_poketouch_options.c` from a few lines the recipe `0278-cheats.json` adds to the game:

| Cheat | Values | Where it acts |
| --- | --- | --- |
| Sure catch | off, on | `Cmd_handleballthrow`: the caught branch is taken when the option is on, whatever the odds |
| Shiny odds | Normal, 1/4096, 1/1024, 1/256, 1/64, 1/16, Always | `CreateBoxMon`, after the Trainer ID is known: for a Pokémon the player will own (not a trainer's, not Unown) that is not already shiny, with the chance chosen a new personality is searched that is shiny and keeps the low byte (gender, ability) and the nature; the game's own 1/8192 stays. A visible wild rolls it when it appears (`CtrWilds_Roll`), not again when its battle starts |
| No encounters | off, on | `DoWildEncounterRateTest`: steps in grass, caves, water and Rock Smash give no encounter (the Safari Zone's too); fishing and scripted battles are not touched |
| Through walls | off, on | `GetCollisionAtCoords`: for the player only, nothing blocks except the edge of the map |
| EXP rate | x1, x2, x4, x8 | `Cmd_getexp`: the experience and the EXP. SHARE experience of a won battle, at most 65535 |
| Infinite PP | off, on | `Cmd_ppreduce`: the player's moves lose nothing |
| Always flee | off, on | `TryRunFromBattle`: the player's run always works (a trainer battle still forbids it before this is asked) |

The shiny search keeps the first 16 bits of the personality free: of the 524288 pairs of halves (65536 high halves, the 8 low halves that make a shiny one of each) about 80
keep the low byte and the nature, so the first is found after a few thousand tries. Random numbers are only drawn when the option is not Normal, so a game that never
uses the page plays as before. `tools/test_cheats_recipe.py` reads the lines the recipe adds; `3ds_port/tests/poketouch_options_test.c` runs the page and the search.

## Instant text

OPTIONS, *Text speed*, fourth value (recipe 0380). `GetTextSpeedSetting` answers `TEXT_SPEED_WHOLE_PAGE` and the text printer prints every
letter up to the next stop (a prompt, a pause, a sound waited for, the end) in one frame, with one copy of the window. Only text printed at
the player's speed changes: texts with a speed of their own and self-running text (`gTextFlags.autoScroll`) do not. The save keeps FAST;
`settings.cfg` has `textinstant=1`.

Checked: `tools/test_text_instant.py` (the game's own `text_printer.c` and the OPTIONS bridge), `settings_test.c`, `poketouch_options_test.c`.
NEEDS VALIDATION in the game (a sign, a battle, a mart, Oak's speech in a new game).

## The event tickets after the League

Every map entered, by a warp or on foot, asks `GiveEventTicketsAfterLeague` (recipe 0381, `overworld.c`): with the game cleared, the Mystic
Ticket (Navel Rock: Lugia, Ho-Oh) and the Aurora Ticket (Birth Island: Deoxys) are added with the flags the event sets. None is given to who
had the event's ticket or fought its Pokemon, and one that does not fit in the pocket is asked again later. No message is shown. The sailor
in Vermilion City offers the two islands once he takes the Rainbow Pass, as in FireRed.

Checked: `tools/test_event_tickets.py` (the recipe's own code). NEEDS VALIDATION in the game (a save past the League, the ferry, both islands).

## Extras (OPTIONS, two pages)

Twelve switches, each off until chosen and kept as `extraN=1` in `settings.cfg` (`CtrSettings_Extra`, ids in `3ds_settings.h`). Nothing changes the save.

| Switch | What it does | Where |
|---|---|---|
| Phys/Special | `CtrMoveSplit_IsPhysical` decides a move's class for damage, Hustle's accuracy and Counter/Mirror Coat; Hidden Power and Weather Ball keep their type's class | recipe 0420, `3ds_move_split.c` |
| Hard mode | trainer levels +2 and a tenth (`CtrOptions_HardLevel`); the action menu refuses BAG in trainer battles (`CtrBattle_BagBlocked`) | recipe 0421 |
| Catch chance | `CtrBattle_CatchPercent` works the game's own odds for the shown ball: no wild Pokemon, no number | recipe 0422 |
| Damage range | `CtrBattle_MoveDamage`: `CalculateBaseDamage`, the same-type bonus and the type chart, rolls 85 to 100; not for double battles, multi-hit moves or moves with fixed or variable damage | recipe 0422 |
| Autosave | five minutes of frames, or a heal; waits until the player is free (no script, no Quest Log, no link, a starter, not a new game over another file) and then runs `CtrSave_Run` | recipe 0423 |
| Rematches | a Pokemon Center heal clears the trainer flags of the ordinary classes; the Party menu's HEAL does not | recipe 0424 |
| Screenshot | L + R + SELECT; `3ds_screenshot.c` | port only |
| Shiny Charm | `CtrOptions_ShinyPersonality` with 1 in 2731 when the cheat is at Normal | port only |
| Center services | in a Pokemon Center's ground floor the party menu offers SERVICES: NATURE (free), EGG MOVES (the relearner's screen with the family's egg moves) and FRIENDSHIP (the number) | recipe 0480 |
| Nature mint | in the Celadon Game Corner's prize room the party menu offers MINT: a new nature for 2000 coins | recipe 0480 |

Sort (recipe 0426, `CtrBag_SortByName`, run by `GoToBagMenu`) sorts the Items and Poke Balls pockets by name, case-blind, each time the Bag opens outside a battle, in the order last chosen; three small buttons right of the lower screen's Bag rail (`FBBallSort`, A-Z / No. / x9) sort again at once through `CtrBag_AskSort`, taken by `Task_BagMenu_HandleInput` (recipe 0428), which builds the list again on the new order. The PC's SORT (recipe 0429, `CtrBox_Sort`; order in `3ds_box_sort.c`, tested by `box_sort_test`) is the plate under PARTY and CLOSE BOX when nothing is in hand; its screen sorts the open box by name, number, level or type. `CtrBox_Sort` copies the thirty places, checks the order is a permutation, and after refilling checks a sum over every byte of every Pokemon and the count (and puts the box back if anything differs). Neither was tried in a build. Statistics (recipe 0425, `CtrSave_Stat`) is a second page of HOME's panel, opened by the money block: the lower screen's code is `HomeStatsPage`. The panel has more pages after it (`3ds_bottom_home_panel_impl.h`, `sHomeStats` is the page, `PT_PAGE_*`): the achievements (`3ds_achievements.h`: a table of eighteen goals, each a counter and a threshold; `HomeAchvPage`; the reached bits are `achv=` in `settings.cfg`, only ever added) and Nuzlocke's (recipe 0470, `HomeNuzlockePage`). Nuzlocke's page reads the used-area bits and a graveyard kept in SaveBlock2's spare filler after them: bytes 32-33 the count lost, byte 34 the next slot, then sixteen entries of species, level and nickname (`CtrNuzlocke_Bury`, called where `CtrNuzlockeReleaseFainted` releases a Pokémon; `CtrSave_Nuz`, `CtrSave_Grave`). Neither page was tried in a build.

Checked: `move_split_test.c`, `screenshot_test.c`, `poketouch_options_test.c`, `settings_test.c`; the recipes apply on top of the others (`tools/bootstrap.py`). Not compiled for the console, not played.
NEEDS VALIDATION in the game: a physical Bite and a special Swift; a Pokemon Center heal and a rematch; five minutes of play; the screenshot file; the pill of the ball in a wild battle.

### Jukebox (Extras 2)

Not switches: *Jukebox tune* plays any of the game's 91 tunes (the bar names it; OFF, or leaving OPTIONS, puts the map's tune back) and
*Jukebox cry* plays the cry of a National Pokedex number. Neither is kept.

### Center services and nature mint

A Pokemon's nature is its personality modulo 25, so a new nature is a new personality: the same low byte (gender and ability), the same
shininess and an Unown's letter, with the four encrypted parts put back in the new order (`tools/test_nature_change.py`). Spinda's spots
and the branch a Wurmple will take follow the new personality. A shiny Unown may have no such personality and is told so. Where SERVICES or
MINT shows, the party menu lists three field moves at most, and may leave out REMEMBER and HEAL: the list holds eight. The mint is not an
item in the prize counter's list: the counter is the game's own script, which the port cannot change.

Checked on a computer (`poketouch_options_test`, `test_nature_change.py`, `test_jukebox_titles.py`, a syntax pass of the patched game files). Not
compiled for the console, not played. NEEDS VALIDATION in the game: a tune and a cry from OPTIONS and the map's tune afterwards; SERVICES in a
Center (a nature, an egg move, the friendship); MINT in the prize room (coins taken, the Summary's new nature).

## Not added, and why

- ZL/ZR for the turbo: the port removed it on purpose (`3ds_fast_forward.h`).
- Run without holding B: the RUN button of the touch screen already does it.
