/* Every choice of the field's scripts, set up by the game's own script_menu.c and menu.c and read back the way the lower screen reads it
 * (3ds_bottom.c ChoiceSnapshot): each menu must reach it with all its rows and each row with its whole text, and the texts must fit their
 * pills. tools/test_field_choices.py builds it with the workspace's sources, the texts of the language under test (texts.inc) and the
 * calls the scripts make (calls.inc). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "global.h"
#include "src/menu.c"
#include "script_menu.h"
#include "constants/menu.h"
#include "constants/seagallop.h"

void DrawSeagallopDestinationMenu(void);   /* script_menu.c, a special: no header has it */

struct Main gMain;
struct Task gTasks[NUM_TASKS];
struct PaletteFadeControl gPaletteFade;
static struct SaveBlock1 sSave1;
static struct SaveBlock2 sSave2;
struct SaveBlock1 *gSaveBlock1Ptr = &sSave1;
struct SaveBlock2 *gSaveBlock2Ptr = &sSave2;
u8 gStringVar1[32], gStringVar2[20], gStringVar3[20], gStringVar4[1000];
u16 gSpecialVar_Result, gSpecialVar_0x8004, gSpecialVar_0x8005, gSpecialVar_LastTalked;
static int failures, flags;

/* ---- the screens that are not up here ---- */
int CtrUnionLeader_Active(void) { return 0; }
int CtrTrade_Active(void) { return 0; }
int CtrChat_Active(void) { return 0; }
static int linkup;
static const u8 *storageNote;
int CtrLinkup_Active(void) { return linkup; }
const u8 *CtrPlayerPc_ItemStorageNote(void) { return storageNote; }
int CtrTrade_InMenu(void) { return 0; }
int CtrOak_ChoiceHost(void) { return 0; }
int CtrMainMenu_Rows(void) { return 0; }
int CtrMainMenu_Cursor(void) { return 0; }
const u8 *CtrMainMenu_LabelText(int r) { (void)r; return NULL; }
void CtrMainMenu_Ask(int r) { (void)r; }
void CtrListMenu_Ask(int r) { (void)r; }
int CtrUnionMsg_Active(void) { return 0; }
int CtrUnionMsg_Text(char *o, int s) { (void)o; (void)s; return 0; }
int CtrUnionMsg_Rect(int *x, int *y, int *w, int *h) { (void)x; (void)y; (void)w; (void)h; return 0; }
int CtrUnionMsg_PlayerWalks(void) { return 0; }
int CtrText_WaitsForButton(void) { return 0; }
int CtrBottom_IsFieldCallback(void) { return 1; }
bool8 IsFieldMessageBoxHidden(void) { return TRUE; }
bool32 InUnionRoom(void) { return FALSE; }

/* ---- windows, text and tasks ---- */
static struct WindowTemplate sWin[32];
static u8 sWinUp[32];
u16 AddWindow(const struct WindowTemplate *t)
{
    for (int i = 1; i < 32; i++)
        if (!sWinUp[i]) { sWinUp[i] = 1; sWin[i] = *t; return i; }
    return WINDOW_NONE;
}
void RemoveWindow(u8 id) { sWinUp[id] = 0; }
u32 GetWindowAttribute(u8 id, u8 a)
{
    if (a == WINDOW_BG) return id < 32 && sWinUp[id] ? sWin[id].bg : 0xFF;
    return a == WINDOW_TILEMAP_LEFT ? sWin[id].tilemapLeft : a == WINDOW_TILEMAP_TOP ? sWin[id].tilemapTop
         : a == WINDOW_WIDTH ? sWin[id].width : a == WINDOW_HEIGHT ? sWin[id].height : 0;
}
u8 GetFontAttribute(u8 f, u8 a) { (void)f; return a == FONTATTR_MAX_LETTER_HEIGHT ? 14 : a == FONTATTR_MAX_LETTER_WIDTH ? 8 : 0; }
u8 GetMenuCursorDimensionByFont(u8 f, u8 w) { (void)f; return w ? 14 : 8; }
s32 GetStringWidth(u8 f, const u8 *s, s16 l) { int n = 0; (void)f; (void)l; while (s[n] != EOS) n++; return n * 6; }
bool16 AddTextPrinter(struct TextPrinterTemplate *t, u8 s, void (*c)(struct TextPrinterTemplate *, u16))
{ (void)s; (void)c; CtrMenu_NoteText(t->windowId, t->x, t->y, t->currentChar); return TRUE; }
u16 AddTextPrinterParameterized(u8 w, u8 f, const u8 *s, u8 x, u8 y, u8 sp, void (*c)(struct TextPrinterTemplate *, u16))
{ (void)f; (void)sp; (void)c; CtrMenu_NoteText(w, x, y, s); return 0; }
u16 AddTextPrinterParameterized2(u8 w, u8 f, const u8 *s, u8 sp, void (*c)(struct TextPrinterTemplate *, u16), u8 a, u8 b, u8 d)
{ (void)f; (void)sp; (void)c; (void)a; (void)b; (void)d; CtrMenu_NoteText(w, 0, 1, s); return 0; }
u8 *StringExpandPlaceholders(u8 *d, const u8 *s)
{
    while (*s != EOS) {
        if (*s == PLACEHOLDER_BEGIN) { for (const u8 *n = sSave2.playerName; *n != EOS;) *d++ = *n++; s += 2; continue; }
        *d++ = *s++;
    }
    *d = EOS;
    return d;
}
u8 CreateTask(TaskFunc f, u8 p)
{ (void)p; for (int i = 0; i < NUM_TASKS; i++) if (!gTasks[i].isActive) { memset(&gTasks[i], 0, sizeof(gTasks[i])); gTasks[i].isActive = 1; gTasks[i].func = f; return i; } return 0; }
void DestroyTask(u8 id) { gTasks[id].isActive = 0; }
bool8 FuncIsActiveTask(TaskFunc f) { for (int i = 0; i < NUM_TASKS; i++) if (gTasks[i].isActive && gTasks[i].func == f) return TRUE; return FALSE; }
bool8 FlagGet(u16 id)
{ return id == FLAG_SYS_GAME_CLEAR ? flags > 1 : id == FLAG_SYS_POKEDEX_GET ? flags > 0 : id == FLAG_SYS_NOT_SOMEONES_PC ? flags > 2 : FALSE; }

void AddTextPrinterParameterized5(u8 w, u8 f, const u8 *s, u8 x, u8 y, u8 sp, void (*c)(struct TextPrinterTemplate *, u16), u8 l, u8 n)
{ (void)f; (void)sp; (void)c; (void)l; (void)n; CtrMenu_NoteText(w, x, y, s); }
void Menu_PrintFormatIntlPlayerName(u8 w, const u8 *s, u16 x, u16 y) { CtrMenu_NoteText(w, x, y, s); }
void DisplayYesNoMenuDefaultYes(void) { static const struct WindowTemplate t = {0, 21, 9, 6, 4, 15, 0x125}; CreateYesNoMenu(&t, FONT_NORMAL, 0, 2, 0x214, 14, 0); }
u8 FindTaskIdByFunc(TaskFunc f) { for (int i = 0; i < NUM_TASKS; i++) if (gTasks[i].isActive && gTasks[i].func == f) return i; return TASK_NONE; }
bool8 QL_AvoidDisplay(void (*f)(void)) { (void)f; return FALSE; }
int CtrUnionGroups_Active(void) { return 0; }
int CtrUnionGroups_Count(void) { return 0; }
void CallWindowFunction(u8 w, void (*f)(u8, u8, u8, u8, u8, u8)) { (void)w; (void)f; }
void ClearWindowTilemap(u8 w) { (void)w; }
void PutWindowTilemap(u8 w) { (void)w; }
void CopyWindowToVram(u8 w, u8 m) { (void)w; (void)m; }
void FillWindowPixelBuffer(u8 w, u8 v) { (void)w; (void)v; }
void FillWindowPixelRect(u8 w, u8 v, u16 x, u16 y, u16 a, u16 b) { (void)w; (void)v; (void)x; (void)y; (void)a; (void)b; }
void SetStdWindowBorderStyle(u8 w, bool8 c) { (void)w; (void)c; }
void ScheduleBgCopyTilemapToVram(u8 b) { (void)b; }
void ScriptContext_Enable(void) {}
void PlaySE(u16 s) { (void)s; }
u8 GetLRKeysPressed(void) { return 0; }

/* CtrBattleText and what it calls, the workspace's own; then the texts of the language and the scripts' calls. */
#include "field_choices.inc"
void CtrBattle_FireRedText(const u8 *t, char *out, int size) { CtrBattleText(t, out, size); }

struct Call { const char *what; u8 kind, left, top, id, extra, rows; const u8 *text[12]; };
#include "calls.inc"

/* ---- the lower screen's side (field_choices_view.c) ---- */
const char *CtrTest_Row(int index, int count, int cols, const char *label, char *shown, int size);
int CtrTest_LabelSize(void);
int CtrTest_Rows(void);

/* The same letters; the spaces that line a price up are the port's to choose. */
static int Same(const char *a, const char *b)
{
    for (;; a++, b++) {
        while (*a == ' ') a++;
        while (*b == ' ') b++;
        if (*a != *b) return 0;
        if (*a == 0) return 1;
    }
}

static void Check(const struct Call *c)
{
    int rows = 0;

    while (rows < 12 && c->text[rows] != NULL)
        rows++;
    if (c->kind == 0) ScriptMenu_Multichoice(c->left, c->top, c->id, c->extra);
    else if (c->kind == 1) ScriptMenu_MultichoiceGrid(c->left, c->top, c->id, FALSE, c->extra);
    else if (c->kind == 2) ScriptMenu_YesNo(c->left, c->top);
    else if (c->kind == 3) { flags = c->extra; CreatePCMenu(); }
    else if (c->kind == 4) { gSpecialVar_0x8004 = c->id; gSpecialVar_0x8005 = c->extra; DrawSeagallopDestinationMenu(); }
    else {
        struct WindowTemplate t = {0, 1, 1, 12, 14, 15, 1};
        struct MenuAction a[12];
        u8 w = AddWindow(&t);
        for (int i = 0; i < rows; i++) a[i].text = c->text[i];
        PrintTextArray(w, FONT_NORMAL, 8, 2, 16, rows, a);
        Menu_InitCursor(w, FONT_NORMAL, 0, 2, 16, rows, 0);
    }
    if (rows == 0)
        rows = c->rows;
    for (int frame = 0; frame < 200; frame++) {
        int up = 0;
        gMain.vblankCounter2++;
        for (int i = 0; i < NUM_TASKS; i++)
            if (gTasks[i].isActive) { up = 1; gTasks[i].func(i); }
        if (!up)
            CtrMenu_TakeAsk();
        if (CtrFieldChoice_Count() != rows) {
            printf("FAIL %s: %d rows below of %d (frame %d)\n", c->what, CtrFieldChoice_Count(), rows, frame);
            failures++;
            break;
        }
    }
    for (int i = 0; i < rows && CtrFieldChoice_Count() == rows; i++) {
        char label[256], full[256], shown[256];
        const char *why;

        memset(label, 0, sizeof(label));
        CtrFieldChoice_Label(i, label, CtrTest_LabelSize());
        if (c->text[i] != NULL) {
            u8 text[200];
            StringExpandPlaceholders(text, c->text[i]);
            CtrBattleText(text, full, sizeof(full));
            if (!Same(label, full)) {
                printf("FAIL %s: row %d is \"%s\", not \"%s\"\n", c->what, i, label, full);
                failures++;
            }
        }
        why = CtrTest_Row(i, rows, CtrFieldChoice_Columns(), label, shown, sizeof(shown));
        if (why != NULL) {
            printf("FAIL %s: row %d \"%s\" %s\n", c->what, i, label, why);
            failures++;
        }
        if (getenv("CHOICES_SHOW")) printf("%s\t%d\t%s\n", c->what, i, shown);
    }
    memset(gTasks, 0, sizeof(gTasks));
    memset(sWinUp, 0, sizeof(sWinUp));
    for (int i = 0; i < 40; i++) gMain.vblankCounter2++;
    if (CtrFieldChoice_IsOpen()) { printf("FAIL %s: still open below once it is gone\n", c->what); failures++; }
}

int main(void)
{
    static const u8 name[] = {0xCC, 0xE3, 0xE3, 0xE3, 0xE3, 0xE3, 0xE3, EOS};
    memcpy(sSave2.playerName, name, sizeof(name));
    for (unsigned i = 0; i < sizeof(sCalls) / sizeof(sCalls[0]); i++)
        Check(&sCalls[i]);
    /* The Cable Club's wait for the others is up below by itself, with no menu and no message; nothing is once it ends. */
    gMain.vblankCounter2 += 100;
    linkup = 1;
    if (!CtrFieldChoice_IsOpen())
        failures++, printf("the link-up's wait is not on the lower screen\n");
    linkup = 0;
    /* The player's PC: its note is what the row under the cursor does. */
    {
        static const u8 row[] = {0xCE, 0xD5, 0xDF, 0xD9, EOS};
        char note[160];

        storageNote = row;
        if (!CtrFieldChoice_Prompt(note, sizeof(note)) || strcmp(note, "Take") != 0)
            failures++, printf("the PC's note is \"%s\"\n", note);
        storageNote = NULL;
    }
    printf("%s field choices: %u menus, %d failures\n", failures ? "FAIL" : "PASS", (unsigned)(sizeof(sCalls) / sizeof(sCalls[0])), failures);
    return failures != 0;
}
