"""Faults found by reading the whole port (recipes 0400-0404 and 3ds_bottom.c's CanRouteDestination), each run from the production source.

Needs a workspace made by tools/bootstrap.py: RNG_TEST_TREE, else build/upstream; skipped without one.
"""
import os
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TREE = Path(os.environ.get('RNG_TEST_TREE') or ROOT / 'build/upstream').resolve()


def function(text, name):
    return re.search(r'^[a-zA-Z][^\n;]*\b' + name + r'\([^;{]*\)\n\{.*?^\}\n', text, re.S | re.M).group(0)


@unittest.skipUnless((TREE / 'src/ctr_bottom_party.c').is_file(), 'needs a bootstrapped, patched workspace')
class PortReviewFixes(unittest.TestCase):
    def source(self, name):
        return (TREE / 'src' / name).read_text(encoding='utf-8')

    def run_c(self, text):
        with tempfile.TemporaryDirectory() as tmp:
            c, exe = Path(tmp) / 'test.c', Path(tmp) / ('test.exe' if os.name == 'nt' else 'test')
            c.write_text('#undef NDEBUG\n#include <assert.h>\n#include <stdint.h>\n#include <string.h>\n#include <stdio.h>\n'
                         'typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;\n'
                         'typedef u8 bool8;\n#define TRUE 1\n#define FALSE 0\n' + text, encoding='utf-8')
            subprocess.run([os.environ.get('CC', 'gcc'), '-std=gnu11', '-O1', '-fsigned-char', '-DPLATFORM_3DS', '-Wall', '-Wextra', '-Werror',
                            '-Wno-type-limits', '-Wno-unused-parameter', '-iquote', str(ROOT / '3ds_port/include'), '-iquote', str(TREE / 'include'), str(c), '-o', str(exe)], check=True)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_every_party_question_is_on_the_lower_screen(self):
        text = self.source('party_menu.c')
        asked = set()
        for name in re.findall(r'^static void (Task_\w+)\(u8 taskId\)\n\{', text, re.M):
            if 'Menu_ProcessInputNoWrapClearOnChoose()' in function(text, name):
                asked.add(name)
        self.assertGreaterEqual(len(asked), 10)
        listed = set(re.findall(r'FuncIsActiveTask\((\w+)\)', function(text, 'CtrBottomParty_YesNoOpen')))
        self.assertEqual(asked - listed, set())

    def test_save_and_pokedex_only_where_start_lists_them(self):
        bottom = (ROOT / '3ds_port/src/3ds_bottom.c').read_text(encoding='utf-8')
        self.run_c('''
#include "3ds_poketouch.h"
static int listed, begun;
static struct { int battle, active; } sSession = {0, 1};
static int sPendingScreen = PT_NONE, sScreen = PT_BAG;
static int CtrStartMenu_Has(u8 e) { return e != PT_SAVE && e != PT_POKEDEX ? 1 : listed; }
static int RouteScreenReady(int mode, int unwinding) { (void)mode; (void)unwinding; return 1; }
static int CtrField_CanOpenBag(void) { return 1; }
static int IsUpdateLinkStateCBActive(void) { return 0; }
static void FreezeObjectEvents(void) { ++begun; }
static void HandleEnforcedLookDirectionOnPlayerStopMoving(void) {}
static void StopPlayerAvatar(void) {}
static void LockPlayerFieldControls(void) {}
#define SE_SELECT 5
static void PlaySE(int id) { (void)id; }
''' + function(bottom, 'CanRouteDestination') + function(self.source('start_menu.c'), 'CtrSave_Begin') + '''
int main(void)
{
    /* The Safari Zone and the Union Room: the Bag's sidebar does not lead to SAVE, and nothing else can begin one. */
    assert(!CanRouteDestination(PT_SAVE, 0) && !CanRouteDestination(PT_POKEDEX, 0) && CanRouteDestination(PT_POKEMON, 0));
    assert(!CtrSave_Begin() && begun == 0);
    listed = 1;
    assert(CanRouteDestination(PT_SAVE, 0) && CanRouteDestination(PT_POKEDEX, 0));
    assert(CtrSave_Begin() && begun == 1);
    return 0;
}
''')

    def test_accented_nicknames_are_whole(self):
        party = self.source('ctr_bottom_party.c')
        self.run_c('''
#include "characters.h"
#define POKEMON_NAME_LENGTH 10
#define PARTY_SIZE 6
enum { SPECIES_NONE, MON_DATA_SPECIES, MON_DATA_IS_EGG, MON_DATA_NICKNAME };
static int gPlayerParty[PARTY_SIZE];
static u8 name[POKEMON_NAME_LENGTH + 1];
static int GetMonData3(int *mon, int what, u8 *out) { (void)mon; if (what == MON_DATA_NICKNAME) memcpy(out, name, sizeof(name)); return what == MON_DATA_SPECIES; }
#define PICK(a, b, c, f, ...) f
#define GetMonData(...) PICK(__VA_ARGS__, GetMonData3, GetMonData2)(__VA_ARGS__)
#define GetMonData2(mon, what) GetMonData3(mon, what, NULL)
''' + function(party, 'CtrText_MapFireRedChar') + function(party, 'CtrBottomParty_Nickname') + '''
static const char *shown(const char *ascii)      /* '#' is E with an acute accent */
{
    static char out[13 + 4];
    int i;

    memset(name, EOS, sizeof(name));
    for (i = 0; ascii[i]; ++i)
        name[i] = ascii[i] == '#' ? 0x06 : (u8)(CHAR_A + ascii[i] - 'A');
    memset(out, '~', sizeof(out));
    CtrBottomParty_Nickname(0, out);
    assert(memchr(out, 0, 13) && out[13] == '~');
    return out;
}
int main(void)
{
    assert(!strcmp(shown("PIKACHU"), "PIKACHU"));
    assert(!strcmp(shown("ABCDEFGHIJ"), "ABCDEFGHIJ"));
    assert(!strcmp(shown("NOSF#RAPTI"), "NOSF\\x01\\x06" "RAPTI"));
    assert(!strcmp(shown("#BCDEFGHI#"), "\\x01\\x06" "BCDEFGHI\\x01\\x06"));
    assert(strlen(shown("##########")) == 12);      /* never past the 13 bytes, and no half letter */
    assert(strlen(shown("A#########")) == 11);
    return 0;
}
''')

    def test_a_blank_sector_is_not_looked_up(self):
        self.run_c('''
#define NUM_SECTORS_PER_SLOT 14
#define NUM_SAVE_SLOTS 2
#define SECTOR_SIGNATURE 0x08012025
#define SAVE_STATUS_OK 1
#define CTR_LOG_GAME 0
#define CtrLog_Write(...) ((void)0)
struct SaveSectorLocation { u8 *data; u16 size; };
struct SaveSector { u8 data[16]; u16 id, checksum; u32 signature; };
static struct SaveSector buffer, *gSaveDataBufferPtr = &buffer;
static u32 gSaveCounter;
static u16 gLastWrittenSector;
static int looked, blank;
static u8 ReadFlashSector(u8 s, struct SaveSector *out) { memset(out, blank ? 0xFF : 0, sizeof(*out)); if (!blank) { out->id = s; out->signature = SECTOR_SIGNATURE; memset(out->data, s + 1, 16); } return 1; }
static u16 CalculateChecksum(void *data, u16 size) { (void)data; (void)size; ++looked; return 0; }
''' + function(self.source('save.c'), 'CopySaveSlotData') + '''
int main(void)
{
    static u8 blocks[NUM_SECTORS_PER_SLOT][16];
    struct SaveSectorLocation at[NUM_SECTORS_PER_SLOT];
    int i;

    for (i = 0; i < NUM_SECTORS_PER_SLOT; ++i) { at[i].data = blocks[i]; at[i].size = 16; }
    blank = 1;
    CopySaveSlotData(0, at);
    assert(looked == 0 && blocks[0][0] == 0);
    blank = 0;
    CopySaveSlotData(0, at);
    assert(looked == NUM_SECTORS_PER_SLOT && blocks[13][15] == 14);
    return 0;
}
''')

    def test_experience_fits_what_the_controllers_read(self):
        text = self.source('battle_script_commands.c')
        body = function(text, 'Cmd_getexp')
        clamp = re.search(r'if \(gBattleMoveDamage > 0x7FFF\)\n\s+gBattleMoveDamage = 0x7FFF;', body)
        self.assertIsNotNone(clamp)
        # after the last boost, before the number is shown and sent
        self.assertGreater(clamp.start(), body.rindex('* 150) / 100'))
        self.assertLess(clamp.start(), body.index('PREPARE_WORD_NUMBER_BUFFER(gBattleTextBuff3'))
        self.assertIn('s16 gainedExp', self.source('battle_controller_player.c'))

    def test_infinite_pp_stays_out_of_link_battles(self):
        body = function(self.source('battle_script_commands.c'), 'Cmd_ppreduce')
        cheat = body[body.index('CtrOptions_InfinitePp()'):body.index('ppToDeduct = 0;')]
        self.assertIn('!(gBattleTypeFlags & BATTLE_TYPE_LINK)', cheat)


if __name__ == '__main__':
    unittest.main()
