/* TEXT SPEED's Instant (recipe 0380) in the game's own text printer: src/text_printer.c of a bootstrapped workspace, whole, with a font that
 * prints a script of one step a character. tools/test_text_instant.py builds and runs it. */
#include <stdio.h>
#include "src/text_printer.c"
#include "src/ctr_poketouch_options.c"

struct Window gWindows[WINDOWS_MAX];
TextFlags gTextFlags;
static struct SaveBlock2 sSave;
struct SaveBlock2 *gSaveBlock2Ptr = &sSave;
static int sInstant;
int CtrSettings_TextInstant(void) { return sInstant; }
void CtrSettings_SetTextInstant(int on) { sInstant = on; }
void SetPokemonCryStereo(u32 val) { (void)val; }
static int sCopies, sPrints, sCallbacks, failures;

#define CHECK(c, m) do { if (!(c)) { printf("FAIL: %s\n", m); failures++; } } while (0)

void CopyWindowToVram(u8 windowId, u8 mode) { (void)windowId; (void)mode; sCopies++; }
void FillWindowPixelBuffer(u8 windowId, u8 fillValue) { (void)windowId; (void)fillValue; }
void FillWindowPixelRect(u8 windowId, u8 fillValue, u16 x, u16 y, u16 width, u16 height)
{ (void)windowId; (void)fillValue; (void)x; (void)y; (void)width; (void)height; }
void CtrMenu_NoteText(u8 windowId, u8 x, u8 y, const u8 *str) { (void)windowId; (void)x; (void)y; (void)str; }

/* 'a' prints a letter, 'P' stops for the player (three frames here), 0 ends; the delay is RenderText's own. */
static u16 Font(struct TextPrinter *p)
{
    if (p->state != RENDER_STATE_HANDLE_CHAR)
    {
        if (p->scrollDistance-- == 0)
            p->state = RENDER_STATE_HANDLE_CHAR;
        return RENDER_UPDATE;
    }
    if (p->delayCounter && p->textSpeed)
    {
        p->delayCounter--;
        return RENDER_UPDATE;
    }
    p->delayCounter = p->textSpeed;
    switch (*p->printerTemplate.currentChar++)
    {
    case 0:
        return RENDER_FINISH;
    case 'P':
        p->state = RENDER_STATE_CLEAR;
        p->scrollDistance = 2;
        return RENDER_UPDATE;
    }
    sPrints++;
    return RENDER_PRINT;
}

static const struct FontInfo sFonts[] = {{.fontFunction = Font}};

static void Callback(struct TextPrinterTemplate *t, u16 cmd) { (void)t; if (cmd == RENDER_PRINT) sCallbacks++; }

static int Run(u8 windowId, u8 speed, int *firstFrame)
{
    int frames = 0;

    sCopies = sPrints = sCallbacks = 0;
    AddTextPrinterParameterized(windowId, 0, (const u8 *)"aaaaaPaaa", 0, 0, speed, Callback);
    while (IsTextPrinterActive(windowId) && frames < 1000)
    {
        RunTextPrinters();
        if (++frames == 1)
            *firstFrame = sPrints;
    }
    return frames;
}

int main(void)
{
    int first, fast, whole;

    SetFontsPointer(sFonts);
    fast = Run(31, 1, &first);
    CHECK(first == 1 && sPrints == 8 && sCopies == 8 && sCallbacks == 8, "Fast is a letter a frame");
    whole = Run(31, TEXT_SPEED_WHOLE_PAGE, &first);
    CHECK(first == 5 && sPrints == 8, "Instant prints up to the prompt in the first frame, and not past it");
    CHECK(sCopies == 2 && sCallbacks == 8, "Instant copies the window once a page and calls back for every letter");
    CHECK(whole < fast && !IsTextPrinterActive(31), "Instant ends, and sooner");
    CHECK(Run(31, 1, &first) == fast && first == 1, "the next message at Fast is Fast again");
    gTextFlags.autoScroll = 1;
    CHECK(Run(0, TEXT_SPEED_WHOLE_PAGE, &first) == fast && first == 1, "text that runs by itself keeps its pace");
    gTextFlags.autoScroll = 0;
    Run(0, 4, &first);
    CHECK(first == 1 && sPrints == 8, "Mid is as before");

    /* The OPTIONS row: Instant is FAST in the save; a value that is no speed is none of the row's four. */
    for (int i = 0; i < CtrPokeTouch_OptionCount(PT_OPT_TEXT_SPEED); ++i)
    {
        CtrPokeTouch_OptionSet(PT_OPT_TEXT_SPEED, i);
        CHECK(CtrPokeTouch_OptionGet(PT_OPT_TEXT_SPEED) == i, "a value of TEXT SPEED reads back");
        CHECK(sSave.optionsTextSpeed == (i > OPTIONS_TEXT_SPEED_FAST ? OPTIONS_TEXT_SPEED_FAST : i) && sInstant == (i == 3), "what TEXT SPEED keeps");
    }
    sSave.optionsTextSpeed = OPTIONS_TEXT_SPEED_MID;     /* a new game */
    CHECK(CtrPokeTouch_OptionGet(PT_OPT_TEXT_SPEED) == OPTIONS_TEXT_SPEED_MID, "a new game starts at Mid");
    for (int i = 3; i < 8; ++i)
    {
        sSave.optionsTextSpeed = i;
        CHECK(CtrPokeTouch_OptionGet(PT_OPT_TEXT_SPEED) >= CtrPokeTouch_OptionCount(PT_OPT_TEXT_SPEED), "an invalid speed is shown as unknown");
    }
    if (!failures)
        puts("PASS instant text");
    return failures != 0;
}
