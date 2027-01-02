# HOME Menu forwarder

`3ds_port/forwarder` builds `TwinEmbers-Forwarder.cia`: a HOME Menu icon that starts
`sdmc:/3ds/twinembers/twinembers.3dsx`, or `twinembers-es.3dsx`, `twinembers-de.3dsx` or
`twinembers-fr.3dsx` (the newest when several are there). It is installed once (FBI or similar); an update of the
game still only replaces the 3DSX. It needs Luma3DS (it uses Luma's `hb:ldr`); without Luma it
shows a message and the game is started from the Homebrew Launcher as before.

Its description reads "Twin Embers vX.Y.Z, a FireRed port for the 3DS (shortcut)": the game's
version comes from `TWIN_EMBERS_VERSION` in `3ds_port/Makefile`. The CIA's own version (shown by
FBI) is `APP_VERSION`, 1.1.0, raised when the forwarder itself changes.

Adapted from the forwarder of ZallaxDev's pokeemerald-3Ds-dualscreen (MIT, NOTICE.md), made for
Twin Embers by kwak8709, received as a ZIP and reviewed before use.

## How it works

1. The forwarder checks that Luma's `hb:ldr` is on and that one of the four games and
   `twinembers.pak` are in `sdmc:/3ds/twinembers/`. If any is missing it does not start
   anything: the top screen shows a checklist (`[ OK ]` / `[MISS]` for Luma3DS, the game and the
   pack), what to do about the first missing one (where to download the game, how to make the pack
   with the Builder and the web page's address), and START goes back to the HOME Menu.
2. It sets `hb:ldr`'s target to the 3DSX, with two arguments: the 3DSX path (`argv[0]`, for its
   RomFS) and `twinembers-forwarder:hbldr-tid=<previous Luma 3DSX title>`.
3. It makes its own title Luma's selected 3DSX title and restarts itself; Luma loads the game in
   its place.
4. The game (`main_game_full.c`, `3ds_forwarder.h`) puts the previous title back as its first
   step. Luma applies it when the game exits: the next start of the icon runs the forwarder again,
   and the usual Homebrew Launcher entry keeps working.

What the ZIP lacked: step 4 existed only in Zallax's game. Without it, after one start from the
icon Luma's 3DSX title stayed the forwarder's until the console restarted: the usual Homebrew
Launcher entry stopped opening the launcher, and the icon itself no longer ran its own code.

Safeguards: the game restores a title only from that exact argument (16 hex digits, an
application title; `3ds_port/tests/forwarder_test.c` in `verify-host`), and only on Luma. The
forwarder never passes its own title as the one to restore (a previous start with an older game
could leave it selected); it falls back to Luma's configured 3DSX title.

## Old 3DS and New 3DS

The game runs in the forwarder's process, under its exheader (`forwarder-rsf.yml`):

- Old 3DS: `SystemMode 64MB`, the default mode, 268 MHz. The New 3DS settings are ignored.
- New 3DS: `CpuSpeed 804MHz` and `EnableL2Cache true`. The game also asks for them at start-up
  (`osSetSpeedupEnable`, which does nothing on an Old 3DS), and `ptm:sysm` is allowed for that.
- The battery is read through `ptm:u` and the notification LED is lit through `mcu::HWC`; both are allowed, and the game
  carries on without either if it is refused.
- Memory stays the 64 MB layout on both (`SystemModeExt Legacy`): the game does not need more,
  and the 124 MB mode would take memory from the HOME Menu's applets.

## Artwork

No artwork is stored in the repository: its source audit admits only text, the rule that keeps
game data out. The pictures are made at build time:

- `ICON_SRC=… BANNER_SRC=…`: the owner's icon and logo pictures. The icon is kept outside the
  repository; since v0.4.0 the banner is the logo published with the README,
  `docs/media/twin-embers-banner.png` (a PNG with real transparency). The Twin Embers logo is by @xsh3d0r_ (Discord). `prepare_art.py` (Pillow) fits the icon into 48x48 and the logo into the 256x128
  banner, transparent around it (the HOME Menu theme shows through). The owner's CIA uses a
  WebP logo with real transparency, taken as it is. A JPEG logo with a painted grey
  checkerboard is cleaned instead (background, enclosed checkerboard and light fringe removed,
  the first logo's "3Ds Dual Screen" subtitle cut away: `--cut-subtitle`, `--base-column`). The art draws on Pokemon designs (a Poke Ball, Charizard-like wings): fine
  on one's own console; publishing it is a separate decision.
- Neither: `make_art.py` draws two flames and the name, with nothing from any game.

The game's 3DSX uses the same icon in the Homebrew Launcher, with the name "Twin Embers":
`make -C 3ds_port ICON_SRC=/path/to/icon.jpg` fits the owner's picture with `prepare_art.py`
(icon only, no banner), and without `ICON_SRC` it takes `make_art.py`'s two flames.

The ZIP's icon (official box art) and banner (the Pokemon logo, plus 576 KB of audio of unknown
origin) are not used. The banner sound is make_art.py's chime in both cases: four synthesized bell
tones rising C, E, G, high C, about two seconds.

## Build

```
make -C 3ds_port/forwarder MAKEROM=/path/to/makerom BANNERTOOL=/path/to/bannertool \
    ICON_SRC=/path/to/icon.jpg BANNER_SRC=docs/media/twin-embers-banner.png
```

`ICON_CROP=0` takes an `ICON_SRC` that already is the 48x48 icon as it is (v0.4.0's was read back
from the v0.3.0 CIA, so the icon did not change).

The name, the description and the icon are written by `make_smdh.py` (byte-identical to bannertool's
on the released icon, but for the last bit of some pixels of its small copy), so they always carry
this version. Without bannertool, `BANNER_BNR=banner.bnr` in place of `BANNER_SRC` takes a banner
already made; the banner carries no version.

Before publishing, check the CIA (v0.7.0 and v0.7.1 went out with v0.5.1 in the description):

```
python3 tools/check_forwarder.py 3ds_port/forwarder/dist/TwinEmbers-Forwarder.cia
```

Needs devkitARM with libctru, Python 3, Pillow, makerom (3DSGuy/Project_CTR) and bannertool. Title ID
`0004000001086500`, product code `CTR-H-TWEM`.

## Checked here, and what needs a console

- The CIA's exheader was read back with ctrtool: title ID, product code, Old 3DS 64 MB prod,
  New 3DS 804 MHz and L2 cache, shared page writing, `ptm:sysm`.
- The game build contains the restore (its `main` reads Luma's shared page) and passes the clean
  release audit.
- Not run on a console or emulator. To check: start from the icon (the game starts); exit and
  start from the icon again (the game starts again, not the Homebrew Launcher); open the usual
  Homebrew Launcher entry (it opens); without the 3DSX on the card (the message); FPS on a New 3DS.
