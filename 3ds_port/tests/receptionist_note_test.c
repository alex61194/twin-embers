/* The receptionist's note on the lower screen (recipes 0351, 0382 and 0384) goes away with her message box. The note's code (union_room.c), the
 * field's message box (field_message_box.c), the menu's rows (menu.c, recipe 0383) and the box's drawing and clearing (new_menu_helpers.c, bg.c) are the workspace's own, cut out by
 * tools/test_receptionist_note.py into receptionist_note.inc; the script played is the exit from the Union Room. */
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "global.h"
#include "gflib.h"
#include "list_menu.h"
#include "menu.h"
#include "palette.h"
#include "strings.h"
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
static int sField = 1, sPrinting, sMenuWindow = WINDOW_NONE, sWaitsA, failures;
static const u8 *sPos;

#define CHECK(c, m) do { if (!(c)) { printf("FAIL: %s\n", m); failures++; } } while (0)

int CtrBottom_IsFieldCallback(void) { return sField; }
int CtrScript_WaitsForButton(void);
int CtrText_WaitsForButton(void) { return sWaitsA || CtrScript_WaitsForButton(); }
const u8 *CtrTextPrinter_Position(u8 id) { (void)id; return sPrinting ? sPos : NULL; }
void CtrBattle_FireRedText(const u8 *t, char *out, int size) { int i; for (i = 0; i < size - 1 && t[i] != EOS; i++) out[i] = t[i]; out[i] = 0; }
u16 StringLength(const u8 *s) { u16 n = 0; while (s[n] != EOS) n++; return n; }
u8 *StringExpandPlaceholders(u8 *d, const u8 *s) { while ((*d = *s++) != EOS) d++; return d; }
void *GetBgTilemapBuffer(u8 bg) { (void)bg; return sMap; }
u32 GetWindowAttribute(u8 id, u8 attr)
{
    if (id != 0)
        return attr == WINDOW_BG ? (id == sMenuWindow ? 0 : 0xFF) : 1;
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

/* menu.c's cursor, and the screens that are not up here. */
static struct { u8 left, top; s8 cursorPos, minCursorPos, maxCursorPos; u8 windowId, fontId, optionWidth, optionHeight, columns, rows; bool8 APressMuted; } sMenu;
static u8 sCtrMenuGrid;
struct PaletteFadeControl gPaletteFade;
static struct SaveBlock2 sSave2;
struct SaveBlock2 *gSaveBlock2Ptr = &sSave2;
u8 gStringVar1[1], gStringVar2[1], gStringVar3[1];
const u8 gText_SelectorArrow2[] = {EOS};
bool32 InUnionRoom(void) { return FALSE; }
u8 GetFontAttribute(u8 f, u8 a) { (void)f; (void)a; return 14; }
u8 Menu_RedrawCursorStub(u8 a, u8 b) { (void)a; (void)b; return 0; }
#define Menu_RedrawCursor Menu_RedrawCursorStub
static void MultichoiceGrid_RedrawCursor(u8 a, u8 b) { (void)a; (void)b; }
int CtrUnionLeader_Active(void);
int CtrTrade_Active(void) { return 0; }
int CtrChat_Active(void) { return 0; }
int CtrLinkup_Active(void) { return 0; }
const u8 *CtrPlayerPc_ItemStorageNote(void) { return NULL; }
int CtrTrade_InMenu(void) { return 0; }
int CtrOak_ChoiceHost(void) { return 0; }
int CtrMainMenu_Rows(void) { return 0; }
int CtrMainMenu_Cursor(void) { return 0; }
const u8 *CtrMainMenu_LabelText(int r) { (void)r; return gStringVar1; }
void CtrMainMenu_Ask(int r) { (void)r; }
static int sListAsk = -1;
void CtrListMenu_Ask(int r) { sListAsk = r; }

#include "receptionist_note.inc"
#include "src/field_message_box.c"

int CtrUnionLeader_Active(void) { return sCtrLeaderFrame != 0 && (s32)(gMain.vblankCounter2 - sCtrLeaderFrame) <= 30; }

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

/* Her question, then the menu: `delay` frames before it reads its first input (12 for TRADE CENTER / COLOSSEUM), 300 frames of waiting,
 * some without a read, the answer, and her next words. */
static void Choice(int delay)
{
    static const u8 question[] = {'W', EOS}, trade[] = {'T', EOS}, battle[] = {'C', EOS}, bye[] = {'B', EOS};
    char out[32];

    ShowFieldMessage(question);
    while (!IsFieldMessageBoxHidden())
        Frame();
    CHECK(CtrFieldChoice_IsOpen() && CtrFieldChoice_Count() == 0, "her question alone has no rows");
    sWaitsA = 1;
    CHECK(CtrFieldChoice_Ready(), "a message that waits for A takes a tap");
    sWaitsA = 0;
    CHECK(!CtrFieldChoice_Ready(), "one that does not wait takes none");
    sMenuWindow = 1;
    CtrMenu_NoteText(1, 8, 2, trade);
    CtrMenu_NoteText(1, 8, 16, battle);
    sMenu.windowId = 1;
    sMenu.maxCursorPos = 1;
    CtrMenu_TakeLabels(1, 0, 2, 0, 14, 0, 2);
    for (int i = 0; i < 300; i++)
    {
        Frame();
        if (i >= delay && (i < 100 || i >= 120))
            CtrMenu_TakeAsk();
        if (i < 100 || i >= 120)
            CHECK(CtrFieldChoice_Count() == 2, "the menu keeps its rows while it is up");
        if (i != 0)                                    /* the frame it is set up counts as a read */
            CHECK(CtrFieldChoice_Ready() == ((i >= delay && i <= 100) || i >= 120), "a row is taken when the menu reads, not before");
        CHECK(CtrFieldChoice_Prompt(out, sizeof(out)) && !strcmp(out, "W"), "with her question as the note");
    }
    CtrFieldChoice_Label(0, out, sizeof(out));
    CHECK(!strcmp(out, "T"), "the first row's label");
    CtrFieldChoice_Label(1, out, sizeof(out));
    CHECK(!strcmp(out, "C"), "the second row's label");
    sMenuWindow = WINDOW_NONE;                         /* chosen: the script destroys the window */
    Frame();
    CHECK(CtrFieldChoice_Count() == 0, "the rows go with the menu");
    ShowFieldMessage(bye);
    while (!IsFieldMessageBoxHidden())
        Frame();
    CHECK(CtrFieldChoice_Count() == 0, "and are not under her next words");
    HideFieldMessageBox();
    Frame();
    CHECK(!CtrFieldChoice_IsOpen(), "nothing is open once the box is gone");
}

/* A long text: its pages are the box's, to the last, and a scroll keeps the line before it. */
static void Pages(void)
{
    static u8 text[701];
    char out[400];
    int i;

    for (i = 0; i < 700; i++)
        text[i] = 'a' + i / 100;
    for (i = 99; i < 600; i += 100)
        text[i] = CHAR_PROMPT_CLEAR;
    text[640] = CHAR_NEWLINE;
    text[660] = CHAR_PROMPT_SCROLL;
    text[700] = EOS;
    ShowFieldMessage(text);
    Frame();
    Frame();
    sPrinting = 1000;
    for (i = 0; i < 6; i++)
    {
        sPos = gStringVar4 + i * 100 + 50;
        CHECK(CtrUnionMsg_Text(out, sizeof(out)) && out[0] == 'a' + i && strlen(out) == 99, "each page is the one the printer is on");
    }
    sPos = gStringVar4 + 610;
    CHECK(CtrUnionMsg_Text(out, sizeof(out)) && out[0] == 'g' && strlen(out) == 60, "the last page up to where it scrolls");
    sPos = gStringVar4 + 670;
    CHECK(CtrUnionMsg_Text(out, sizeof(out)) && out[0] == 'g' && strlen(out) == 59, "then the line before the scroll and the next");
    sPrinting = 0;
    CHECK(CtrUnionMsg_Text(out, sizeof(out)) && strlen(out) == 59, "a finished text stays on its last lines");
    while (!IsFieldMessageBoxHidden())
        Frame();
    /* The last page is out: the script waits for the button, and OK is offered until it is pressed. */
    CHECK(!CtrFieldChoice_Ready(), "no OK before the script waits");
    for (i = 0; i < 20; i++)
    {
        Frame();
        CtrScript_NoteButtonWait();
        CHECK(CtrFieldChoice_IsOpen() && CtrFieldChoice_Count() == 0 && CtrFieldChoice_Ready(), "OK on the last page");
    }
    gMain.newKeys = A_BUTTON;
    CtrScript_NoteButtonWait();
    CHECK(!CtrFieldChoice_Ready(), "and it is gone once pressed");
    gMain.newKeys = 0;
    /* The save she asks for prints in the same box by itself (start_menu.c). */
    gStringVar4[0] = 'S';
    gStringVar4[1] = EOS;
    CtrFieldMessage_NoteReceptionist();
    CHECK(Frame() && CtrUnionMsg_Text(out, sizeof(out)) && !strcmp(out, "S"), "the save's question is the note");
}

/* The groups to join: only the places with a group are rows, and a row is the place it has on the list. */
static void Groups(void)
{
    static const u8 ana[] = {'A', EOS}, bob[] = {'B', EOS};
    struct ListMenu *list = (struct ListMenu *)gTasks[1].data;
    char out[32];

    gTasks[1].isActive = TRUE;
    list->template.totalItems = 16;
    list->template.maxShowed = 5;
    list->template.windowId = sMenuWindow = 2;
    for (int i = 0; i < 40; i++)
    {
        Frame();
        CtrListMenu_Seen(1);
        CtrUnionGroups_Begin();
        CHECK(CtrFieldChoice_IsOpen() && CtrFieldChoice_Count() == 0 && CtrFieldChoice_Ready(), "no group: open, no rows, BACK works");
    }
    for (int i = 0; i < 40; i++)
    {
        Frame();
        CtrListMenu_Seen(1);
        CtrUnionGroups_Begin();
        CtrUnionGroups_Add(0, ana);
        CtrUnionGroups_Add(3, bob);
        CHECK(CtrFieldChoice_Count() == 2 && CtrFieldChoice_Ready() && CtrFieldChoice_Columns() == 0, "a row for each group");
        CHECK(CtrFieldChoice_Cursor() == 0, "the cursor's row");
    }
    CtrFieldChoice_Label(1, out, sizeof(out));
    CHECK(!strcmp(out, "B"), "the second group's name");
    CtrMenu_Ask(1);
    CHECK(sListAsk == 3, "its row is its place on the list");
    list->cursorPos = 1;
    CtrFieldChoice_IsOpen();
    CHECK(sListAsk == 3, "down from the first goes past the empty places");
    list->cursorPos = 3;
    CHECK(CtrFieldChoice_IsOpen() && CtrFieldChoice_Cursor() == 1, "on the second");
    list->cursorPos = 4;
    CtrFieldChoice_IsOpen();
    CHECK(sListAsk == 3, "down from the last stays");
    list->cursorPos = 2;
    CtrFieldChoice_IsOpen();
    CHECK(sListAsk == 0, "up goes back");
    CtrUnionMsg_NoteText(gStringVar4);                 /* "asked to join, please wait" */
    CHECK(Frame() && CtrFieldChoice_IsOpen() && CtrFieldChoice_Count() == 0, "the names go with the list");
    gTasks[1].isActive = FALSE;
    sMenuWindow = WINDOW_NONE;
}

/* The leader's wait ends with the room's next words. */
static void Leader(void)
{
    sCtrLeaderFrame = gMain.vblankCounter2 | 1;
    CHECK(CtrUnionLeader_Active(), "the leader waits");
    CtrUnionMsg_NoteText(gStringVar4);
    CHECK(!CtrUnionLeader_Active(), "and is asked about a player at once");
    HideFieldMessageBox();
    Frame();
}

int main(void)
{
    gObjectEvents[1].graphicsId = OBJ_EVENT_GFX_CABLE_CLUB_RECEPTIONIST;
    gMain.vblankCounter2 = 0xFFFFFFF0u;
    Conversation("the first words on a map just loaded (an empty BG0) are the note");
    CHECK((sMap[14 * 32] & 0x3FF) == 0 && sMap[14 * 32] != 0, "a cleared box leaves tile 0 with a palette");
    Conversation("so are those of the next conversation");

    Choice(12);
    Choice(0);
    Pages();
    Groups();
    Leader();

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
