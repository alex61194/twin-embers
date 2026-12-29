/* The lower screen's half of field_choices_test.c: 3ds_poketouch.c's own rectangles, letters and case, apart from the game's headers. */
#include "poketouch_render_test.c"

int CtrTest_LabelSize(void) { return (int)sizeof(((CtrPokeTouchChoice *)0)->label[0]); }
int CtrTest_Rows(void) { return PT_CHOICE_MAX; }

/* The row as the Poke Ball choice draws it; why it is not whole, or NULL. */
const char *CtrTest_Row(int index, int count, int cols, const char *label, char *shown, int size)
{
    static CtrPokeTouchView v;
    CtrPokeTouchChoice *c = &v.choice;
    static int ready;
    int tw, i;

    if (!ready && getenv("PT_PREVIEW_WIDTHS")) {
        FILE *f = fopen(getenv("PT_PREVIEW_WIDTHS"), "rb");
        assert(f && fread(fontWidths, 1, sizeof(fontWidths), f) == sizeof(fontWidths));
        fclose(f);
        if (getenv("PT_PREVIEW_SMALLWIDTHS")) {
            f = fopen(getenv("PT_PREVIEW_SMALLWIDTHS"), "rb");
            assert(f && fread(smallWidths, 1, sizeof(smallWidths), f) == sizeof(smallWidths));
            fclose(f);
        }
    }
    ready = 1;
    memset(c, 0, sizeof(*c));
    c->on = 1;
    c->count = (uint8_t)count;
    c->cols = (uint8_t)cols;
    snprintf(c->label[index], sizeof(c->label[index]), "%s", label);
    CtrTextCase_Touch(&v);
    snprintf(shown, (size_t)size, "%s", c->label[index]);
    for (i = 0; shown[i]; ++i)
        if ((unsigned char)shown[i] < 0x20 && shown[i] != 1 && shown[i] != 2 && shown[i] != '\n' && !(i && (shown[i - 1] == 1 || shown[i - 1] == 2)))
            return "has a control code";
    CtrPokeTouchRect r = FBallChRow(c, index);
    tw = FBallChSmall(c) ? SmallWidth(shown) : UiTextWidth(shown, 1);
    if (r.h < 14)
        return "is lower than its letters";
    if (FBCH_TEXT_X + tw > r.w - 6)     /* BallChoiceScreen's own limit */
        return "does not fit its pill beside the dot";
    return NULL;
}
