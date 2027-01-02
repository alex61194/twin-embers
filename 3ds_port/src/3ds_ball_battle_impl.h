/* The battle's lists in the Poke Ball style, on the shared frame (3ds_ball_frame_impl.h): the moves, a double battle's targets, the Party (in battle
 * and on the field) and the battle Bag. Included after the field Bag, whose bag picture and pocket pieces it uses; 3ds_battle_ui_impl.h hands these
 * screens over while the style is on (BrOwns) and keeps the action menu, the Safari Zone and the Embers style. The touch codes are the same. */

static int BrOwns(int state)
{
    return sStyleBall && (state == BUI_MOVE || state == BUI_TARGET || state == BUI_PARTY || state == BUI_BAG);
}

/* ---- Rectangles ---- */
static CtrPokeTouchRect BrCard(int i)                   /* the moves and the targets, in the controller's 2x2 order, under the tray of balls */
{
    CtrPokeTouchRect r = {(int16_t)(6 + 156 * (i & 1)), (int16_t)(32 + 69 * (i >> 1)), 152, 66};
    return r;
}
static CtrPokeTouchRect BrSlot(int i)                   /* the Party: two columns of three, as its D-pad walks them */
{
    CtrPokeTouchRect r = {(int16_t)(6 + 156 * (i & 1)), (int16_t)(5 + 55 * (i >> 1)), 152, 52};
    return r;
}
static CtrPokeTouchRect BrBagRow(int i)
{
    CtrPokeTouchRect r = {124, (int16_t)(5 + 33 * i), 178, 29};
    return r;
}
static CtrPokeTouchRect BrBagMenuRow(int n, int i)
{
    CtrPokeTouchRect r = {102, (int16_t)(92 - 15 * n + 30 * i), 116, 26};
    return r;
}
static const CtrPokeTouchRect sBrConfirm = {160, 186, 98, 21};   /* picking several Pokemon */
static const CtrPokeTouchRect sBrUse = {186, 185, 70, 19};       /* the Bag's USE: the chosen row again */
static const CtrPokeTouchRect sBrRail = {302, 5, 18, 161};
static const CtrPokeTouchRect sBrBerries = {43, 6, 35, 30};

static int BrHit(const CtrBattleView *v, int x, int y)
{
    int back = UiIn(&sBfExit, x, y);

    if (v->state == BUI_MOVE || v->state == BUI_TARGET) {
        for (int i = 0; i < 4; ++i) {
            CtrPokeTouchRect r = BrCard(i);

            if ((v->state == BUI_MOVE ? v->move[i].present : v->target[i].present) && UiIn(&r, x, y))
                return i;
        }
        return back ? BUI_CANCEL : -1;
    }
    if (v->state == BUI_PARTY) {
        const CtrBattleParty *p = &v->pty;

        if (p->mode == BUI_PTY_SHOWCASE)
            return -1;
        if (p->panel == BUI_PTY_TEXT || p->panel == BUI_PTY_LEVELUP)
            return BUI_PTY_MESSAGE;
        if (p->panel == BUI_PTY_ACTIONS || p->panel == BUI_PTY_YESNO) {
            int n = p->menuCount > 8 ? 8 : p->menuCount;

            for (int i = 0; i < n; ++i) {
                CtrPokeTouchRect r = BPMenuRow(n, i);

                if (UiIn(&r, x, y))
                    return BUI_PTY_MENU + i;
            }
            return -1;
        }
        if (p->mode == BUI_PTY_MULTI && UiIn(&sBrConfirm, x, y))
            return BUI_PTY_CONFIRM;
        if (back)
            return p->mode == BUI_PTY_FORCED ? -1 : BUI_PTY_CANCEL;
        for (int i = 0; i < 6; ++i) {
            CtrPokeTouchRect r = BrSlot(i);

            if (p->present[i] && UiIn(&r, x, y))
                return BUI_PTY_SLOT + i;
        }
        return -1;
    }
    {
        const CtrBattleBag *b = &v->bag;

        if (b->message[0])
            return BUI_BAG_MESSAGE;
        if (b->menuCount > 0) {
            int n = b->menuCount > 3 ? 3 : b->menuCount;

            for (int i = 0; i < n; ++i) {
                CtrPokeTouchRect r = BrBagMenuRow(n, i);

                if (UiIn(&r, x, y))
                    return BUI_BAG_MENU + i;
            }
            return -1;
        }
        if (back)
            return BUI_BAG_CANCEL;
        if (b->berries && UiIn(&sBrBerries, x, y))
            return BUI_BAG_BERRIES;
        if (BBagSelRow(b) >= 0 && UiIn(&sBrUse, x, y))
            return BUI_BAG_ROW + BBagSelRow(b);
        if (b->count > BUI_BAG_ROWS && UiIn(&sBrRail, x, y))
            return BUI_BAG_RAIL;
        for (int i = 0; i < BUI_BAG_ROWS; ++i) {
            CtrPokeTouchRect r = BrBagRow(i);

            if (b->row[i].item && UiIn(&r, x, y))
                return BUI_BAG_ROW + i;
        }
    }
    return -1;
}

/* Where the Bag's list goes for a finger at `y` of its rail: the cursor that puts the thumb's middle there. */
static int BrBagRailTarget(const CtrBattleBag *b, int y)
{
    int span = sBrRail.h, left = b->count - BUI_BAG_ROWS, thumb, first, t;

    if (left <= 0)
        return -1;
    thumb = span * BUI_BAG_ROWS / b->count;
    thumb = thumb < 16 ? 16 : thumb;
    t = y - sBrRail.y - thumb / 2;
    t = t < 0 ? 0 : t > span - thumb ? span - thumb : t;
    first = (t * left * 2 + (span - thumb)) / (2 * (span - thumb));
    first = first > left ? left : first;
    t = first + (y < sBrRail.y ? 0 : y >= sBrRail.y + span ? BUI_BAG_ROWS - 1 : (y - sBrRail.y) * (BUI_BAG_ROWS - 1) / span);
    return t > b->count - 1 ? b->count - 1 : t;
}

/* ---- Small pieces ---- */
static void BrHollow(const CtrPokeTouchRect *r, const char *word)
{
    UiRoundFill(r->x, r->y, r->w, r->h, 5, BF_PILL_DARK);
    if (word)
        UiText(word, r->x + (r->w - UiTextWidth(word, 1)) / 2, r->y + (r->h - UI_TEXT_H) / 2, BL_PINK, BF_PILL_DARK, 1, r->x + r->w - 4);
}

/* A little flat label, 13 tall, its right edge or its left at x. Returns its width. */
static int BrTag(int x, int y, const char *text, uint16_t c, int right)
{
    int w = UiTextWidth(text, 1) + 12;

    if (right)
        x -= w;
    UiRoundFill(x, y, w, 13, 4, c);
    UiText(text, x + 6, y + 2, EM_WHITE, c, 1, x + w - 1);
    return w;
}

static void BrNoteClear(void)
{
    Fill(0, BO_BAND_Y + 8, 260, H - BO_BAND_Y - 8, BL_WHITE);
}

static void BrMark(CtrDirtyList *dirty, const CtrPokeTouchRect *r)
{
    CtrDirty_Add(dirty, r->x, r->y, r->x + r->w, r->y + r->h);
}

/* ---- The moves: a card in the colour of the move's type with a darker strip for its numbers ---- */
static void BrMove(int i, const CtrBattleView *v)
{
    CtrPokeTouchRect r = BrCard(i);
    const CtrBattleMove *m = &v->move[i];
    int on = v->showCursor && v->cursor == i, press = v->pressed == i, numbers = m->power[0] && m->power[0] != '-', x;
    uint16_t c, strip, white = EM_WHITE;
    char text[24];

    TsBgRect(r.x, r.y, r.w, r.h);
    if (!m->present) {
        BrHollow(&r, NULL);
        return;
    }
    c = UiTypeColor(m->type);
    if (BLuma(c) > 140)                                  /* white words on every type: the palest ones a shade down */
        c = Em2Lerp(c, UI_RGB(0, 0, 0), 44, 255);
    if (press)
        c = Em2Lerp(c, UI_RGB(0, 0, 0), 32, 255);
    strip = Em2Lerp(c, UI_RGB(0, 0, 0), 96, 255);
    UiRoundFill(r.x, r.y, r.w, r.h, 5, on ? white : strip);
    UiRoundFill(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 4, strip);
    UiRoundFill(r.x + 2, r.y + 2, r.w - 4, 24, 4, c);
    Fill(r.x + 2, r.y + 12, r.w - 4, 32, c);
    if (on)
        BfCursor(r.x + 8, r.y + 8);
    x = r.x + (on ? 22 : 10);
    Em2Text(m->name, x, r.y + 9, white, c, r.x + r.w - 8);
    BTypePill(r.x + 9, r.y + 26, m->typeName, c);
    BFxBadge(m->matchup, r.x + r.w - 9, r.y + 26, r.w - 18 - (UiTextWidth(m->typeName, 1) + 12) - 5, 1);
    if (numbers)
        snprintf(text, sizeof(text), "%s %s", CTR_TR("Pow", "Pot", "St\xC3\xA4", "Pui"), m->power);
    else
        snprintf(text, sizeof(text), "%s", CTR_TR("Status", "Estado", "Status", "Statut"));
    UiText(text, r.x + 10, r.y + 50, white, strip, 1, r.x + 54);
    if (m->accuracy[0] && m->accuracy[0] != '-') {
        snprintf(text, sizeof(text), "%s %s", CTR_TR("Acc", "Pre", "Gen", "Pr\xC3\xA9"), m->accuracy);
        UiText(text, r.x + 53, r.y + 50, white, strip, 1, r.x + 98);
    }
    snprintf(text, sizeof(text), "PP %u/%u", m->pp, m->maxPp);
    UiTextRight(text, r.x + r.w - 8, r.y + 50, m->pp * 4 <= m->maxPp ? UI_RGB(255, 214, 90) : white, strip, 1);
}

static void BrMoveNote(const CtrBattleView *v)
{
    int sel = v->cursor >= 0 && v->cursor < 4 && v->move[v->cursor].present ? v->cursor : 0, right = 14 + BF_NOTE_W;
    const CtrBattleMove *m = &v->move[sel];
    char chance[24], name[40];

    BrNoteClear();
    if (!m->present)
        return;
    if (m->stab)
        right -= BrTag(right, BF_NOTE_Y - 2, "STAB", BL_REDTXT, 1) + 7;
    if (m->effectChance || m->dmgHigh) {
        if (m->dmgHigh)                                 /* DAMAGE RANGE: of the foe's HP, then the effect's chance */
            snprintf(chance, sizeof(chance), m->effectChance ? "%u-%u%% + %u%%" : "%u-%u%%", m->dmgLow, m->dmgHigh, m->effectChance);
        else
            snprintf(chance, sizeof(chance), "%s %u%%", CTR_TR("Effect", "Efecto", "Effekt", "Effet"), m->effectChance);
        UiTextRight(chance, right, BF_NOTE_Y, BF_DIM, BL_WHITE, 1);
        right -= UiTextWidth(chance, 1) + 8;
    }
    Em2Fit(m->name, right - 14, name, sizeof(name));
    UiText(name, 14, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, right + 2);
    /* With move details off there is no description, so the note names the category. */
    BfNoteBody(m->desc[0] ? m->desc
               : !m->power[0] || m->power[0] == '-' ? CTR_TR("Status move", "Movimiento de estado", "Statusattacke", "Statut")
               : !m->special ? CTR_TR("Physical move", "Ataque f\xC3\xADsico", "Physischer Angriff", "Capacit\xC3\xA9 physique")
               : CTR_TR("Special move", "Ataque especial", "Spezialangriff", "Capacit\xC3\xA9 sp\xC3\xA9" "ciale"), BF_NOTE_Y + 15, BF_NOTE_W);
}

/* ---- A double battle's targets: white cards with a strip in the side's colour ---- */
static void BrTarget(int i, const CtrBattleView *v)
{
    CtrPokeTouchRect r = BrCard(i);
    const CtrBattleTarget *t = &v->target[i];
    int on = v->showCursor && v->cursor == i;
    uint16_t side = t->side ? UI_RGB(48, 98, 196) : UI_RGB(150, 22, 26), face = v->pressed == i ? BM_PRESSED : BM_CARD_FACE;
    const char *word = t->side ? CTR_TR("Ally", "Aliado", "Partner", "Alli\xC3\xA9") : CTR_TR("Foe", "Rival", "Gegner", "Ennemi");
    char text[20];

    TsBgRect(r.x, r.y, r.w, r.h);
    if (!t->present) {
        BrHollow(&r, NULL);
        return;
    }
    UiRoundFill(r.x, r.y, r.w, r.h, 5, on ? EM_WHITE : side);
    UiRoundFill(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 4, side);
    UiRoundFill(r.x + 4, r.y + 23, r.w - 8, r.h - 27, 3, face);
    if (on)
        BfCursor(r.x + 8, r.y + 7);
    UiTextRight(word, r.x + r.w - 9, r.y + 8, UI_RGB(255, 224, 218), side, 1);
    Em2Text(t->name, r.x + (on ? 22 : 10), r.y + 8, EM_WHITE, side, r.x + r.w - 15 - UiTextWidth(word, 1));
    snprintf(text, sizeof(text), CTR_TR("Lv%u", "Nv%u", "Lv%u", "Nv%u"), t->level);
    UiText(text, r.x + 10, r.y + 30, BM_INK, face, 1, r.x + 60);
    BFxBadge(t->matchup, r.x + r.w - 9, r.y + 27, 90, 1);
    LlHpBar(r.x + 10, r.y + 47, t->side ? 72 : 132, t->hp, t->maxHp);
    if (t->side) {
        snprintf(text, sizeof(text), "%u/%u", t->hp, t->maxHp);
        UiTextRight(text, r.x + r.w - 10, r.y + 47, BM_INK, face, 1);
    }
}

/* ---- The Party ---- */
static void BrSlotDraw(int i, const CtrBattleView *v)
{
    static const char *const code[7] = {"", CTR_TR("Psn", "Env", "Gif", "Psn"), CTR_TR("Par", "Par", "Par", "Par"), CTR_TR("Slp", "Dor", "Slf", "Som"), CTR_TR("Frz", "Con", "Gfr", "Gel"), CTR_TR("Brn", "Que", "Brt", "Br\xC3\xBB"), CTR_TR("PKRS", "PKRS", "PKRS", "PKRS")};
    static const uint16_t tint[7] = {0, UI_RGB(160, 64, 160), UI_RGB(190, 142, 12), UI_RGB(108, 116, 140), UI_RGB(56, 146, 200), UI_RGB(214, 84, 36), UI_RGB(190, 78, 148)};
    static const uint16_t verdict[5] = {0, UI_RGB(40, 138, 70), UI_RGB(112, 112, 128), UI_RGB(56, 112, 196), UI_RGB(112, 112, 128)};
    const CtrBattleParty *p = &v->pty;
    CtrPokeTouchRect r = BrSlot(i);
    int out = p->present[i] && !p->egg[i] && p->hp[i] == 0, on = p->cursor == i, barred = BPartyBarred(p, i), right = r.x + 144, levelLeft = right, tagW = BPartyTagWidth(p, i), left = r.x + 52;
    uint16_t face = v->pressed == BUI_PTY_SLOT + i ? BM_PRESSED : out ? UI_RGB(246, 214, 208) : barred ? UI_RGB(222, 218, 220) : BM_CARD_FACE, ink = out ? BL_REDTXT : barred ? BM_DIM : BM_INK;
    char text[24];

    TsBgRect(r.x, r.y, r.w, r.h);
    if (!p->present[i]) {
        BrHollow(&r, CTR_TR("- empty -", "- vac\xC3\xADo -", "- leer -", "- vide -"));
        return;
    }
    if (on)
        BfCardChosen(r.x, r.y, r.w, r.h, face);
    else {
        UiRoundFill(r.x, r.y, r.w, r.h, 5, BM_CARD_EDGE);
        UiRoundFill(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 4, face);
    }
    BfPlate(r.x + 26, r.y + 26, 22, out || barred ? UI_RGB(226, 216, 212) : BF_CREAM);
    if (BPartyIconOf(i, p->icon[i], p->mode == BUI_PTY_SHOWCASE)) {
        int top = r.y + 7 + BPartyBounce(p, i);

        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x) {
                uint8_t index = sBPIcon[i].pixels[(y + (p->iconFrame[i] & 1) * 32) * 32 + x];

                if (index)
                    Px(r.x + 10 + x, top + y, out ? Tone(sBPIcon[i].pal[index], 0) : sBPIcon[i].pal[index]);
            }
    }
    if (p->mode == BUI_PTY_MULTI && p->entry[i] >= BUI_PTY_FIRST) {      /* its place in the order, over the plate's foot */
        char digit[2] = {(char)('1' + p->entry[i] - BUI_PTY_FIRST), 0};

        BfDisc(r.x + 42, r.y + 40, 9, EM_WHITE);
        BfDisc(r.x + 42, r.y + 40, 8, BL_REDTXT);
        UiText(digit, r.x + 42 - UiTextWidth(digit, 1) / 2, r.y + 36, EM_WHITE, BL_REDTXT, 1, r.x + 50);
        left += 3;
    }
    if (!p->egg[i]) {
        snprintf(text, sizeof(text), CTR_TR("Lv%u", "Nv%u", "Lv%u", "Nv%u"), p->level[i]);
        levelLeft = right - UiTextWidth(text, 1);
        UiTextRight(text, right, r.y + 7, ink, face, 1);
    }
    Em2Text(p->name[i], r.x + 52, r.y + 7, ink, face, levelLeft - 4);
    if (p->shiny[i])
        UiNameStar(p->name[i], r.x + 52, r.y + 7, levelLeft - 1, r.x + 42, r.y + 8);
    if (p->egg[i])
        return;
    LlHpBar(r.x + 52, r.y + 20, 92, p->hp[i], p->maxHp[i]);
    if (out || (p->status[i] >= 1 && p->status[i] <= 6)) {
        const char *name = out ? CTR_TR("Fnt", "Deb", "Bes", "K.O.") : code[p->status[i]];

        /* The verdict on what is being taught is the more important label: the condition makes way where both would not fit. */
        if (!tagW || left + UiTextWidth(name, 1) + 12 + 4 + tagW <= right)
            left += BrTag(left, r.y + 33, name, out ? BL_REDTXT : tint[p->status[i]], 0) + 4;
    }
    if (tagW) {
        Em2Fit(sBPartyTagText[p->tag[i]], right - left - 12, text, sizeof(text));
        BrTag(right, r.y + 33, text, verdict[p->tag[i]], 1);
    } else {
        snprintf(text, sizeof(text), "%u/%u", p->hp[i], p->maxHp[i]);
        UiTextRight(text, right, r.y + 35, ink, face, 1);
    }
}

static void BrPartyButtons(const CtrBattleView *v)
{
    const CtrBattleParty *p = &v->pty;

    if (p->mode == BUI_PTY_MULTI)
        BmPill(&sBrConfirm, CtrUiText(UIS_PTY_CONFIRM), p->button == 0, v->pressed == BUI_PTY_CONFIRM, 1);
    if (p->mode != BUI_PTY_FORCED && p->mode != BUI_PTY_SHOWCASE)
        BfExit(v->pressed == BUI_PTY_CANCEL, p->panel == BUI_PTY_NONE && (p->mode == BUI_PTY_MULTI ? p->button == 1 : p->cursor < 0) ? 2 : 1);
}

static void BrPartyNote(const CtrBattleView *v)
{
    const CtrBattleParty *p = &v->pty;
    const char *text = p->caption[0] ? p->caption
                     : p->mode == BUI_PTY_FORCED ? CTR_TR("A Pok\xC3\xA9mon must be sent out.", "Tienes que sacar un Pok\xC3\xA9mon.", "Ein Pok\xC3\xA9mon muss antreten.", "Un Pok\xC3\xA9mon doit \xC3\xAAtre envoy\xC3\xA9.")
                     : p->mode == BUI_PTY_TARGET ? CTR_TR("Use on which one?", "\xC2\xBF" "En cu\xC3\xA1l lo usas?", "Auf welches anwenden?", "Sur lequel ?") : CTR_TR("Choose a Pok\xC3\xA9mon.", "Elige un Pok\xC3\xA9mon.", "W\xC3\xA4hle ein Pok\xC3\xA9mon.", "Choisissez un Pok\xC3\xA9mon.");

    if (p->mode == BUI_PTY_MULTI && p->entryLimit) {
        char picked[48];

        snprintf(picked, sizeof(picked), CTR_TR("%u of %u picked", "%u de %u elegidos", "%u von %u gew\xC3\xA4hlt", "%u sur %u choisis"), p->entryCount, p->entryLimit);
        UiText(picked, 14, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, sBrConfirm.x - 4);
        BfNoteBody(text, BF_NOTE_Y + 21, BF_NOTE_W);
    } else if (UiTextWidth(text, 1) > BF_NOTE_W)
        BfNote(NULL, text);
    else
        BfNote(text, p->mode == BUI_PTY_SHOWCASE ? CTR_TR("The battle is about to begin.", "El combate va a empezar.", "Der Kampf beginnt gleich.", "Le combat va commencer.")
                     : CTR_TR("Tap a card or use the D-pad and A.", "Toca una tarjeta o usa la cruceta y A.", "Tippe eine Karte an oder nutze Kreuz und A.", "Touchez une carte ou la croix + A."));
}

/* A list of pills on a white card over the dimmed screen: the Party's and the battle Bag's menus. */
static void BrMenuCard(CtrPokeTouchRect first, CtrPokeTouchRect last, int top)
{
    CtrPokeTouchRect all = {0, 0, W, H};
    int x = first.x - 9, y = first.y - 9 - top, w = last.x + last.w + 9 - x, h = last.y + last.h + 9 - y;

    UiDim(&all);
    BmCard(x, y, w, h);
}

static void BrPartyMenu(const CtrBattleView *v)
{
    const CtrBattleParty *p = &v->pty;
    int n = p->menuCount > 8 ? 8 : p->menuCount;
    CtrPokeTouchRect lo, hi;

    if (n <= 0)
        return;
    lo = hi = BPMenuRow(n, 0);
    for (int i = 1; i < n; ++i) {
        CtrPokeTouchRect r = BPMenuRow(n, i);

        if (r.x > hi.x)
            hi.x = r.x;
        if (r.y > hi.y)
            hi.y = r.y;
    }
    BrMenuCard(lo, hi, 0);
    for (int i = 0; i < n; ++i) {
        CtrPokeTouchRect r = BPMenuRow(n, i);

        BmPill(&r, p->menuName[i], p->menuCursor == i, v->pressed == BUI_PTY_MENU + i, 1);
    }
}

/* A Rare Candy's level up: the Pokemon and its two levels on the strip of a white card, the six stats with what they gained, the message below. */
static void BrLevelUp(const CtrBattleView *v)
{
    static const char *const sLabels[6] = {CTR_TR("Max HP", "PS m\xC3\xA1x.", "Max. KP", "PV max"), CTR_TR("Attack", "Ataque", "Angriff", "Attaque"), CTR_TR("Defense", "Defensa", "Vert.", "D\xC3\xA9" "fense"), CTR_TR("Sp. atk", "At. esp.", "Sp. Ang.", "Att. Sp\xC3\xA9."), CTR_TR("Sp. def", "Def. esp.", "Sp. Ver.", "D\xC3\xA9" "f. Sp\xC3\xA9."), CTR_TR("Speed", "Velocidad", "Init.", "Vitesse")};
    const CtrBattleParty *p = &v->pty;
    int slot = p->lvSlot < 6 ? p->lvSlot : 0;
    char text[32];

    BfGround(0, 0);
    BmCard(8, 6, 304, 162);
    UiRoundFill(10, 8, 300, 38, 4, BM_STRIP);
    Fill(10, 28, 300, 18, BM_STRIP);
    BfPlate(38, 30, 21, BF_CREAM);
    if (BPartyIcon(slot, p->icon[slot]))
        for (int y = 2; y < 31; ++y)
            for (int x = 0; x < 32; ++x) {
                uint8_t index = sBPIcon[slot].pixels[y * 32 + x];

                if (index)
                    Px(22 + x, 11 + y, sBPIcon[slot].pal[index]);
            }
    UiText(p->name[slot], 68, 23, EM_WHITE, BM_STRIP, 1, 190);
    snprintf(text, sizeof(text), CTR_TR("Lv%u", "Nv%u", "Lv%u", "Nv%u"), p->lvLevel);
    UiTextRight(text, 300, 23, EM_WHITE, BM_STRIP, 1);
    {
        int x = 300 - UiTextWidth(text, 1) - 14;

        for (int i = 0; i < 4; ++i)
            Fill(x + i, 24 + i, 1, 7 - 2 * i, EM_WHITE);
        snprintf(text, sizeof(text), CTR_TR("Lv%u", "Nv%u", "Lv%u", "Nv%u"), p->lvLevel > 1 ? p->lvLevel - 1 : 1);
        UiTextRight(text, x - 8, 23, BL_PINK, BM_STRIP, 1);
    }
    for (int i = 0; i < 6; ++i) {
        int x = 22 + (i & 1) * 146, y = 66 + (i >> 1) * 34;

        UiText(sLabels[i], x, y, BM_DIM, BM_CARD_FACE, 1, x + 70);
        snprintf(text, sizeof(text), "%u", p->lvStat[i]);
        UiTextRight(text, x + 98, y, BM_INK, BM_CARD_FACE, 1);
        snprintf(text, sizeof(text), "%+d", p->lvGain[i]);
        UiTextRight(text, x + 130, y, UI_RGB(32, 134, 66), BM_CARD_FACE, 1);
        if (i < 4)
            Fill(x, y + 19, 130, 1, BM_RULE);
    }
    Em2Wrap(p->message, 14, BF_NOTE_Y, 292, 2, 14, BL_BAND, BL_WHITE);
    UiTextRight(CTR_TR("Tap to continue", "Toca para seguir", "Tippen zum Fortfahren", "Touchez pour continuer"), 306, 222, BF_DIM, BL_WHITE, 1);
}

static void BrParty(const CtrBattleView *v)
{
    const CtrBattleParty *p = &v->pty;

    if (p->panel == BUI_PTY_LEVELUP) {
        BrLevelUp(v);
        return;
    }
    BfGround(0, 0);
    for (int i = 0; i < 6; ++i)
        BrSlotDraw(i, v);
    BrPartyNote(v);
    BrPartyButtons(v);
    if (p->panel == BUI_PTY_TEXT)
        BMessageWindow(p->message);
    else if (p->panel == BUI_PTY_ACTIONS || p->panel == BUI_PTY_YESNO)
        BrPartyMenu(v);
}

/* ---- The battle Bag: the field Bag's layout with its one pocket and the Berry Pouch's key ---- */
static void BrBag(const CtrBattleView *v)
{
    const CtrBattleBag *b = &v->bag;
    const char *title = CTR_TR("Items", "Objetos", "Items", "Objets");
    int sel = BBagSelRow(b), closing = b->menuCount == 0 && !b->message[0] && b->cursor >= b->count;
    char text[40];

    BfGround(0, 0);
    BfPill(6, 6, 35, 30, 1, 0);
    BItemDraw(13, 11, 9, 1);
    if (b->berries) {
        BfPill(sBrBerries.x, sBrBerries.y, sBrBerries.w, sBrBerries.h, 0, v->pressed == BUI_BAG_BERRIES);
        BItemDraw(b->berries, sBrBerries.x + 5, sBrBerries.y + 3, 1);
    }
    UiText(title, 61 - UiTextWidth(title, 1) / 2, 43, EM_WHITE, BL_DEEP, 1, 120);
    BfPlate(61, 104, 46, BF_CREAM);
    FBBallBagPicture(0, v->playerFemale, 29, 70);
    if (b->selItem) {
        BfDisc(98, 143, 17, BM_CARD_EDGE);
        BfDisc(98, 143, 15, EM_WHITE);
        BItemDraw(b->selItem, 86, 131, 1);
    }
    for (int i = 0; i < BUI_BAG_ROWS; ++i) {
        CtrPokeTouchRect r = BrBagRow(i);
        int on = b->first + i == b->cursor, press = v->pressed == BUI_BAG_ROW + i, right = r.x + r.w - 9, x = r.x + (on ? 46 : 34);
        uint16_t face = BfPillFace(on, press);

        if (!b->row[i].item)
            continue;
        BfPill(r.x, r.y, r.w, r.h, on, press);
        BfDisc(r.x + 17, r.y + 14, 12, on ? BF_CREAM : BF_PILL_DARK);
        BItemDraw(b->row[i].item, r.x + 5, r.y + 2, 1);
        if (on)
            BfCursor(r.x + 32, r.y + 9);
        if (b->pocket != 1) {
            snprintf(text, sizeof(text), "x%u", b->row[i].qty > 999 ? 999 : b->row[i].qty);
            UiText(text, right - UiTextWidth(text, 1), r.y + 10, on ? BL_REDTXT : BL_PINK, face, 1, right + 2);
            right -= UiTextWidth(text, 1) + 6;
        }
        Em2Fit(b->row[i].name, right - x, text, sizeof(text));
        UiText(text, x, r.y + 10, on ? BL_REDTXT : EM_WHITE, face, 1, right + 2);
    }
    BfRail(sBrRail.x + 5, sBrRail.y + 1, sBrRail.h - 2, b->first, BUI_BAG_ROWS, b->count);
    BfExit(v->pressed == BUI_BAG_CANCEL, closing ? 2 : 1);
    if (!b->selItem)
        BfNote(CTR_TR("Close the Bag", "Cerrar la mochila", "Beutel schlie\xC3\x9F" "en", "Fermer le sac"), NULL);
    else {
        int room = sel >= 0 ? sBrUse.x - 20 : BF_NOTE_W;

        Em2Fit(b->selName, room, text, sizeof(text));
        UiText(text, 14, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, 14 + room + 2);
        BfNoteBody(b->selDesc, BF_NOTE_Y + 17, BF_NOTE_W);
        if (sel >= 0)
            BmPill(&sBrUse, CTR_TR("Use", "Usar", "Benutzen", "Utiliser"), 0, v->pressed == BUI_BAG_ROW + sel, 0);
    }
    if (b->message[0])
        BMessageWindow(b->message);
    else if (b->menuCount > 0) {
        int n = b->menuCount > 3 ? 3 : b->menuCount;
        CtrPokeTouchRect lo = BrBagMenuRow(n, 0);

        BrMenuCard(lo, BrBagMenuRow(n, n - 1), b->selItem ? 26 : 0);
        if (b->selItem) {
            BItemDraw(b->selItem, lo.x - 2, lo.y - 29, 1);
            Em2Text(b->selName, lo.x + 25, lo.y - 20, BM_INK, BM_CARD_FACE, lo.x + lo.w);
        }
        for (int i = 0; i < n; ++i) {
            CtrPokeTouchRect r = BrBagMenuRow(n, i);

            BmPill(&r, b->menuName[i], b->menuCursor == i, v->pressed == BUI_BAG_MENU + i, 1);
        }
    }
}

/* ---- The whole screen, and only what changed in it ---- */
static void BrDraw(const CtrBattleView *v)
{
    if (v->state == BUI_PARTY)
        BrParty(v);
    else if (v->state == BUI_BAG)
        BrBag(v);
    else {
        BfGround(2, v->pressed == BUI_CANCEL);
        BStrip(v);
        for (int i = 0; i < 4; ++i)
            if (v->state == BUI_MOVE)
                BrMove(i, v);
            else
                BrTarget(i, v);
        if (v->state == BUI_MOVE)
            BrMoveNote(v);
        else
            BfNote(CTR_TR("Target", "Objetivo", "Ziel", "Cible"),
                   CTR_TR("Which Pok\xC3\xA9mon should the move hit?", "\xC2\xBF" "A qu\xC3\xA9 Pok\xC3\xA9mon ataca?", "Welches Pok\xC3\xA9mon angreifen?", "Quel Pok\xC3\xA9mon viser ?"));
    }
}

static void BrUpdate(uint16_t *canvas, const CtrBattleView *old, const CtrBattleView *v, CtrDirtyList *dirty)
{
    static const CtrPokeTouchRect all = {0, 0, W, H}, note = {0, BO_BAND_Y + 8, 260, H - BO_BAND_Y - 8}, button = {BF_EXIT_X - BF_EXIT_R, BF_EXIT_Y - BF_EXIT_R, 2 * BF_EXIT_R, 2 * BF_EXIT_R};

    if (v->state == BUI_PARTY && old->state == BUI_PARTY) {
        CtrBattleView still = *old;

        memcpy(still.pty.iconFrame, v->pty.iconFrame, sizeof(still.pty.iconFrame));
        if (v->pty.panel != BUI_PTY_NONE && memcmp(&still, v, sizeof(still)) == 0)
            return;                                     /* under a menu the icons stay as they were */
        if (BPartyMenuOnly(old, v)) {
            int n = v->pty.menuCount > 8 ? 8 : v->pty.menuCount;

            for (int i = 0; i < n; ++i)
                if ((old->pty.menuCursor == i) != (v->pty.menuCursor == i) || (old->pressed == BUI_PTY_MENU + i) != (v->pressed == BUI_PTY_MENU + i)) {
                    CtrPokeTouchRect r = BPMenuRow(n, i);

                    Fill(r.x, r.y, r.w, r.h, BM_CARD_FACE);
                    BmPill(&r, v->pty.menuName[i], v->pty.menuCursor == i, v->pressed == BUI_PTY_MENU + i, 1);
                    BrMark(dirty, &r);
                }
            return;
        }
        if (BPartySlotsOnly(&old->pty, &v->pty)) {
            for (int i = 0; i < 6; ++i)
                if ((old->pty.cursor == i) != (v->pty.cursor == i) || old->pty.iconFrame[i] != v->pty.iconFrame[i]
                    || (old->pressed == BUI_PTY_SLOT + i) != (v->pressed == BUI_PTY_SLOT + i)) {
                    CtrPokeTouchRect r = BrSlot(i);

                    BrSlotDraw(i, v);
                    BrMark(dirty, &r);
                }
            if (old->pressed != v->pressed || old->pty.cursor != v->pty.cursor) {
                BrPartyButtons(v);
                if (v->pty.mode != BUI_PTY_FORCED && v->pty.mode != BUI_PTY_SHOWCASE)
                    BrMark(dirty, &button);
                if (v->pty.mode == BUI_PTY_MULTI)
                    BrMark(dirty, &sBrConfirm);
            }
            return;
        }
    } else if (v->state == BUI_BAG && old->state == BUI_BAG) {
        if (memcmp(&old->bag, &v->bag, sizeof(v->bag)) == 0 && old->pressed == v->pressed)
            return;
    } else if (!BScreenChanged(old, v)) {               /* the moves or the targets: the cards, the note that follows the cursor, the button */
        for (int i = 0; i < 4; ++i)
            if (BLooksChanged(old, v, i)) {
                CtrPokeTouchRect r = BrCard(i);

                if (v->state == BUI_MOVE)
                    BrMove(i, v);
                else
                    BrTarget(i, v);
                BrMark(dirty, &r);
            }
        if (v->state == BUI_MOVE && old->cursor != v->cursor) {
            BrMoveNote(v);
            BrMark(dirty, &note);
        }
        if ((old->pressed == BUI_CANCEL) != (v->pressed == BUI_CANCEL)) {
            BfExit(v->pressed == BUI_CANCEL, 1);
            BrMark(dirty, &button);
        }
        return;
    }
    CtrBattleUi_Draw(canvas, v);
    EmSurface();
    BrMark(dirty, &all);
}
