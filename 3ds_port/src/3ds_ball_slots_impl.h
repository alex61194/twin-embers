/* Poke Ball: the save slots' screen, shown before the game starts (3ds_slots_ui.c; its rules are in 3ds_slots_screen.c): the five slots as cards, the
 * chosen one with the cursor, COPY (X) and RESTORE (Y) beside the title; or the two backup copies of one, the question before one is put in
 * place, or a message. CtrPokeTouch_SlotsHit gives the key a tap stands for, or the slot. */
static const CtrPokeTouchRect kSlCopy = {150, 5, 78, 21}, kSlBack = {232, 5, 82, 21}, kSlYes = {60, 122, 96, 28}, kSlNo = {164, 122, 96, 28};

static CtrPokeTouchRect SlRow(int i)
{
    CtrPokeTouchRect r = {6, (int16_t)(31 + i * 27), 308, 26};
    return r;
}

static CtrPokeTouchRect SlCopyRow(int i)
{
    CtrPokeTouchRect r = {6, (int16_t)(40 + i * 62), 308, 54};
    return r;
}

int CtrPokeTouch_SlotsHit(const CtrSlotsScreen *s, int x, int y)
{
    if (s->mode == CTR_SLOTS_MODE_MESSAGE)
        return CTR_SLOTS_KEY_A;
    if (s->mode != CTR_SLOTS_MODE_LIST && UiIn(&sBfExit, x, y))
        return CTR_SLOTS_KEY_B;
    if (s->mode == CTR_SLOTS_MODE_ASK)
        return UiIn(&kSlYes, x, y) ? CTR_SLOTS_KEY_A : UiIn(&kSlNo, x, y) ? CTR_SLOTS_KEY_B : -1;
    for (int i = 0; i < (s->mode == CTR_SLOTS_MODE_LIST ? CTR_SLOT_COUNT : 2); ++i) {
        CtrPokeTouchRect r = s->mode == CTR_SLOTS_MODE_LIST ? SlRow(i) : SlCopyRow(i);

        if (UiIn(&r, x, y))
            return PT_SLOTS_HIT_ROW + i;
    }
    if (s->mode == CTR_SLOTS_MODE_LIST)
        return UiIn(&kSlCopy, x, y) ? CTR_SLOTS_KEY_X : UiIn(&kSlBack, x, y) ? CTR_SLOTS_KEY_Y : -1;
    return -1;
}

static void SlCard(const CtrPokeTouchRect *r, int on, int full)
{
    uint16_t face = full ? BM_CARD_FACE : UI_RGB(236, 222, 220);

    if (on)
        BfCardChosen(r->x, r->y, r->w, r->h, face);
    else {
        UiRoundFill(r->x, r->y, r->w, r->h, 5, BM_CARD_EDGE);
        UiRoundFill(r->x + 2, r->y + 2, r->w - 4, r->h - 4, 4, face);
    }
}

/* A slot's or a copy's name and time at (x, y); with nothing to play, what it is. */
static void SlInfo(const CtrSlotInfo *c, int x, int y, int right, const char *none)
{
    uint16_t face = c->exists && c->valid && c->hasData ? BM_CARD_FACE : UI_RGB(236, 222, 220);
    char text[24];

    if (c->exists && !c->valid)
        UiText(CTR_TR("Not a whole save", "Archivo no v\xC3\xA1lido", "Ung\xC3\xBCltige Datei", "Fichier non valide"), x, y, BL_REDTXT, face, 1, right);
    else if (!c->exists || !c->hasData)
        UiText(none, x, y, BM_DIM, face, 1, right);
    else {
        UiText(c->name, x, y, BM_INK, face, 1, right - 60);
        snprintf(text, sizeof(text), "%u:%02u", c->hours, c->minutes);
        UiTextRight(text, right, y, BL_REDTXT, face, 1);
    }
}

void CtrPokeTouch_SlotsDraw(uint16_t *canvas, const CtrSlotsScreen *s)
{
    static const char *const when[2] = {CTR_TR("The last start", "El \xC3\xBAltimo inicio", "Der letzte Start", "Le dernier d\xC3\xA9marrage"),
                                        CTR_TR("The start before", "El inicio anterior", "Der Start davor", "Celui d'avant")};
    const char *none = CTR_TR("New game", "Partida nueva", "Neues Spiel", "Nouvelle partie");
    int list = s->mode == CTR_SLOTS_MODE_LIST, message = s->mode == CTR_SLOTS_MODE_MESSAGE;
    char title[48];

    sCanvas = canvas;
    BfGround(0, 0);
    if (!list)
        BfExit(0, !message);
    if (list || message)
        snprintf(title, sizeof(title), "%s", CTR_TR("Saved games", "Partidas", "Spielst\xC3\xA4nde", "Sauvegardes"));
    else
        snprintf(title, sizeof(title), CTR_TR("Copies of slot %d", "Copias de la ranura %d", "Sicherungen von Platz %d", "Copies de la partie %d"), s->lastTap);
    UiText(title, 14, 10, EM_WHITE, BL_DEEP, 1, list ? 146 : 300);
    if (message) {
        BmCard(24, 44, 272, 112);
        Em2Wrap(s->message[0], 40, 60, 240, 2, 15, BM_INK, BM_CARD_FACE);
        Em2Wrap(s->message[1], 40, 98, 240, 3, 15, BM_DIM, BM_CARD_FACE);
        BfNote(CTR_TR("Touch to go on", "Toca para seguir", "Zum Fortfahren tippen", "Touchez pour continuer"), "");
        return;
    }
    if (s->mode == CTR_SLOTS_MODE_ASK) {
        BmCard(24, 40, 272, 120);
        Em2Wrap(CTR_TR("Put this copy in the slot?", "\xC2\xBFPoner esta copia en la ranura?", "Diese Sicherung einsetzen?", "Mettre cette copie en place ?"), 40, 54, 240, 2, 15, BM_INK, BM_CARD_FACE);
        SlInfo(&s->copy[s->copyChoice], 40, 88, 280, "");
        BmPill(&kSlYes, CTR_TR("Yes", "S\xC3\xAD", "Ja", "Oui"), 1, 0, 0);
        BmPill(&kSlNo, CTR_TR("No", "No", "Nein", "Non"), 0, 0, 0);
        BfNote(CTR_TR("A: yes   B: no", "A: s\xC3\xAD   B: no", "A: ja   B: nein", "A : oui   B : non"),
               CTR_TR("The save there now is kept, not deleted.", "La partida de ahora se guarda aparte, no se borra.", "Der jetzige Stand bleibt erhalten.", "La partie actuelle est gard\xC3\xA9" "e \xC3\xA0 part."));
        return;
    }
    if (!list) {
        for (int i = 0; i < 2; ++i) {
            CtrPokeTouchRect r = SlCopyRow(i);
            int on = s->cursor == i, full = s->copy[i].exists && s->copy[i].valid && s->copy[i].hasData;

            SlCard(&r, on, full);
            if (on)
                BfCursor(r.x + 9, r.y + 9);
            UiText(when[i], r.x + 26, r.y + 10, BM_DIM, full ? BM_CARD_FACE : UI_RGB(236, 222, 220), 1, r.x + r.w - 12);
            SlInfo(&s->copy[i], r.x + 26, r.y + 31, r.x + r.w - 12, CTR_TR("None", "Ninguna", "Keine", "Aucune"));
        }
        BfNote(CTR_TR("Backup copies", "Copias de seguridad", "Sicherungen", "Copies de secours"),
               CTR_TR("Touch one to put it back. You are asked first.", "Toca una para recuperarla. Antes te preguntar\xC3\xA1.", "Zum Zur\xC3\xBC" "ckholen antippen. Du wirst gefragt.", "Touchez pour la remettre. On vous demandera."));
        return;
    }
    BmPill(&kSlCopy, CTR_TR("X Copy", "X Copiar", "X Kopie", "X Copier"), 0, 0, 0);
    BmPill(&kSlBack, CTR_TR("Y Restore", "Y Recuperar", "Y Zur\xC3\xBC" "ck", "Y Reprendre"), 0, 0, 0);
    for (int i = 0; i < CTR_SLOT_COUNT; ++i) {
        CtrPokeTouchRect r = SlRow(i);
        const CtrSlotInfo *c = &s->slot[i];
        int on = s->cursor == i, full = c->exists && c->valid && c->hasData;
        char number[4];

        SlCard(&r, on, full);
        if (on)
            BfCursor(r.x + 9, r.y + 8);
        BfDisc(r.x + 33, r.y + 13, 8, full ? BL_REDTXT : UI_RGB(190, 170, 168));
        snprintf(number, sizeof(number), "%d", i + 1);
        UiText(number, r.x + 33 - UiTextWidth(number, 1) / 2, r.y + 9, EM_WHITE, full ? BL_REDTXT : UI_RGB(190, 170, 168), 1, r.x + 42);
        SlInfo(c, r.x + 50, r.y + 9, r.x + r.w - 12, none);
    }
    snprintf(title, sizeof(title), CTR_TR("Slot %d", "Ranura %d", "Platz %d", "Partie %d"), s->cursor + 1);
    BfNote(title, CTR_TR("Touch it again or press A to play. Nothing here deletes a save.", "T\xC3\xB3" "cala otra vez o pulsa A para jugar. Aqu\xC3\xAD no se borra nada.",
                         "Nochmal antippen oder A: spielen. Hier wird nichts gel\xC3\xB6scht.", "Touchez encore ou A pour jouer. Rien n'est supprim\xC3\xA9 ici."));
}
