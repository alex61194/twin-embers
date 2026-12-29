/* The receptionist's note on the lower screen (recipes 0351 and 0382) goes away with her message box. The note's code (union_room.c), the
 * field's message box (field_message_box.c) and the box's drawing and clearing (new_menu_helpers.c, bg.c) are the workspace's own, cut out by
 * tools/test_receptionist_note.py into receptionist_note.inc; the script played is the exit from the Union Room. */
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "global.h"
#include "gflib.h"
#include "task.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_message_box.h"
#include "field_player_avatar.h"
#include "new_menu_helpers.h"
#include "quest_log.h"
#include "script.h"
#include "text_window.h"
#include "constants/event_objects.h"

struct Main gMain;
struct Task gTasks[NUM_TASKS];
struct ObjectEvent gObjectEvents[OBJECT_EVENTS_COUNT];
struct PlayerAvatar gPlayerAvatar;
static struct SaveBlock1 sSave1;
struct SaveBlock1 *gSaveBlock1Ptr = &sSave1;
TextFlags gTextFlags;
u8 gStringVar4[1000];
u16 gSpecialVar_LastTalked;
u8 gQuestLogState;
static u16 sMap[32 * 32];
static int sField = 1, sPrinting, failures;
static const u8 *sPos;

#define CHECK(c, m) do { if (!(c)) { printf("FAIL: %s\n", m); failures++; } } while (0)

int CtrBottom_IsFieldCallback(void) { return sField; }
int CtrText_WaitsForButton(void) { return 0; }
const u8 *CtrTextPrinter_Position(u8 id) { (void)id; return sPrinting ? sPos : NULL; }
void CtrBattle_FireRedText(const u8 *t, char *out, int size) { int i; for (i = 0; i < size - 1 && t[i] != EOS; i++) out[i] = t[i]; out[i] = 0; }
u16 StringLength(const u8 *s) { u16 n = 0; while (s[n] != EOS) n++; return n; }
u8 *StringExpandPlaceholders(u8 *d, const u8 *s) { while ((*d = *s++) != EOS) d++; return d; }
void *GetBgTilemapBuffer(u8 bg) { (void)bg; return sMap; }
u32 GetWindowAttribute(u8 id, u8 attr)
{
    (void)id;
    return attr == WINDOW_TILEMAP_LEFT ? 2 : attr == WINDOW_TILEMAP_TOP ? 15 : attr == WINDOW_WIDTH ? 26 : attr == WINDOW_HEIGHT ? 4 : 0;
}
u8 GetObjectEventIdByLocalIdAndMap(u8 l, u8 n, u8 g) { (void)l; (void)n; (void)g; return 1; }
bool8 IsMsgSignpost(void) { return FALSE; }
void LoadStdWindowFrameGfx(void) {}
void LoadSignpostWindowFrameGfx(void) {}
void LoadQuestLogWindowTiles(u8 bg, u16 t) { (void)bg; (void)t; }
void CommitQuestLogWindow1(void) {}
void FillWindowPixelBuffer(u8 w, u8 v) { (void)w; (void)v; }
void PutWindowTilemap(u8 w) { (void)w; }
void ClearWindowTilemap(u8 w) { (void)w; }
void CopyWindowToVram(u8 w, u8 m) { (void)w; (void)m; }
void CallWindowFunction(u8 w, void (*f)(u8, u8, u8, u8, u8, u8)) { (void)w; f(0, 2, 15, 26, 4, 15); }
void AddTextPrinterDiffStyle(bool8 s) { (void)s; sPrinting = 10; sPos = gStringVar4; }
u16 RunTextPrinters_CheckPrinter0Active(void) { if (sPrinting) sPrinting--; return sPrinting != 0; }
u8 CreateTask(TaskFunc f, u8 p) { (void)p; memset(&gTasks[0], 0, sizeof(gTasks[0])); gTasks[0].func = f; gTasks[0].isActive = TRUE; return 0; }
void DestroyTask(u8 id) { gTasks[id].isActive = FALSE; }
u8 FindTaskIdByFunc(TaskFunc f) { return gTasks[0].isActive && gTasks[0].func == f ? 0 : TASK_NONE; }
const u8 PalletTown_Text_PressStartToOpenMenu[1], PalletTown_Text_PressStartToOpenMenuCopy[1], PalletTown_ProfessorOaksLab_Text_PressStartToOpenMenu[1];
const u8 CtrTouchText_TrainerTips[1], CtrTouchText_TrainerTipsCopy[1], CtrTouchText_OpenMenu[1];
void CopyTileMapEntry(const u16 *src, u16 *dest, s32 palette1, s32 tileOffset, s32 palette2);
#undef CTR_ASSET_READ
#define CTR_ASSET_READ(p, n) ((void)0)

void FillBgTilemapBufferRect(u8 bg, u16 tile, u8 x, u8 y, u8 w, u8 h, u8 pal)
{
    (void)bg;
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            CopyTileMapEntry(&tile, &sMap[j * 32 + i], pal, 0, 0);
}

#include "receptionist_note.inc"
#include "src/field_message_box.c"

static int Frame(void)
{
    gMain.vblankCounter2++;
    if (gTasks[0].isActive)
        gTasks[0].func(0);
    return CtrUnionMsg_Active();
}

static void Conversation(const char *when)
{
    static const u8 first[] = {'O', 'N', 'E', EOS}, second[] = {'T', 'W', 'O', EOS};
    char out[32];
    int unseen = 0, lost = 0;

    ShowFieldMessage(first);
    while (!IsFieldMessageBoxHidden())
        unseen += !Frame();
    CHECK(unseen <= 1, when);                          /* only the frame before the box is drawn */
    CHECK(CtrUnionMsg_Text(out, sizeof(out)) && !strcmp(out, "ONE"), "the first message is the note");
    ShowFieldMessage(second);
    while (!IsFieldMessageBoxHidden())
        lost += !Frame();
    CHECK(lost == 0, "the note stays from one message to the next");
    CHECK(CtrUnionMsg_Text(out, sizeof(out)) && !strcmp(out, "TWO"), "the second message is the note");
    CHECK(!CtrUnionMsg_PlayerWalks(), "nobody walks while she speaks");
    gObjectEvents[0].heldMovementActive = TRUE;
    CHECK(CtrUnionMsg_PlayerWalks(), "the player's walk from the door is live above");
    gObjectEvents[0].heldMovementActive = FALSE;
    HideFieldMessageBox();                             /* releaseall */
    CHECK(!Frame(), "the note goes away with the box");
    for (int i = 0; i < 300; i++)
        CHECK(!Frame(), "and does not come back");
}

int main(void)
{
    gObjectEvents[1].graphicsId = OBJ_EVENT_GFX_CABLE_CLUB_RECEPTIONIST;
    gMain.vblankCounter2 = 0xFFFFFFF0u;
    Conversation("the first words on a map just loaded (an empty BG0) are the note");
    CHECK((sMap[14 * 32] & 0x3FF) == 0 && sMap[14 * 32] != 0, "a cleared box leaves tile 0 with a palette");
    Conversation("so are those of the next conversation");

    CtrUnionMsg_NoteText(gStringVar4);                 /* a text whose box never comes */
    for (int i = 0; i < 9; i++)
        Frame();
    FillBgTilemapBufferRect(0, 0x200, 0, 14, 30, 6, 15);
    CHECK(!Frame(), "a note whose box never came is not taken for the next box's");
    CtrUnionMsg_NoteText(gStringVar4);
    CHECK(Frame(), "a box that is up takes the note at once");
    sField = 0;
    CHECK(!Frame(), "leaving the field drops it");
    if (failures == 0)
        printf("PASS receptionist note\n");
    return failures != 0;
}
