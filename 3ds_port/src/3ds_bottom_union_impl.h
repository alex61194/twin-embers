/* The Union Room's wait for the others on the lower screen (included by 3ds_bottom.c). A link leader waits for players (Trade, battles,
 * the minigames): the game reads START to begin when enough have come (CtrUnionLeader_CanStart) and B to give up. Here it is a choice of
 * its own, drawn with the field choice's buttons: START (only when the game would take it) and CANCEL, and what is missing in the note.
 * The words are the port's (CTR_TR), not FireRed's; a tap sends the game its START or its B. */

extern int CtrUnionLeader_Active(void);
extern int CtrUnionLeader_Needed(void);
extern int CtrUnionLeader_CanStart(void);

static void UnionLeaderFill(CtrPokeTouchChoice *c)
{
    int needed = CtrUnionLeader_Needed(), rows = 0;

    memset(c->label, 0, sizeof(c->label));
    if (CtrUnionLeader_CanStart())
        snprintf(c->label[rows++], sizeof(c->label[0]), "%s", CTR_TR("START", "EMPEZAR", "START", "LANCER"));
    snprintf(c->label[rows++], sizeof(c->label[0]), "%s", CTR_TR("CANCEL", "CANCELAR", "ABBRECHEN", "ANNULER"));
    c->count = (uint8_t)rows;
    c->cols = 1;
    c->cursor = 0;
    if (needed > 1)
        snprintf(c->prompt, sizeof(c->prompt), CTR_TR("%d players are missing.", "Faltan %d jugadores.", "Es fehlen %d Spieler.", "Il manque %d joueurs."), needed);
    else if (needed == 1)
        snprintf(c->prompt, sizeof(c->prompt), "%s", CTR_TR("1 player is missing.", "Falta 1 jugador.", "Es fehlt 1 Spieler.", "Il manque 1 joueur."));
    else
        snprintf(c->prompt, sizeof(c->prompt), "%s", CTR_TR("Everyone is here. START begins.", "Ya est\xC3\xA1n todos. EMPEZAR comienza.",
                                                            "Alle sind da. START beginnt.", "Tout le monde est l\xC3\xA0. Touchez LANCER."));
}

/* The key a row sends: START for the first row while the game takes it, B (the game's own CANCEL) for the last. */
static uint16_t UnionLeaderKey(int row)
{
    return CtrUnionLeader_CanStart() && row == 0 ? K_START : K_B;
}

/* The room's messages (invitations, "X has left", the link's notices): the game's message box is left out above and the page it is on is the
 * note (the choice's prompt); while the box waits for A (the end of a page) there is one pill, OK, which gives the game that A (recipe 0310).
 * Only when no row of a menu is up: a YES/NO or a list keeps its rows. */
extern int CtrUnionMsg_Active(void);
extern int CtrText_WaitsForButton(void);
extern int CtrUnionGroups_Active(void);
extern int CtrUnionGroups_Count(void);

static int UnionMsgFill(CtrPokeTouchChoice *c)
{
    if (CtrUnionGroups_Active() && CtrUnionGroups_Count() == 0) {      /* the list of groups to join (recipe 0384), still empty */
        snprintf(c->prompt, sizeof(c->prompt), "%s", CTR_TR("No group yet. Wait for one, or touch BACK.", "Todav\xC3\xAD" "a no hay ning\xC3\xBAn grupo. Espera o toca VOLVER.",
                                                            "Noch keine Gruppe. Warte oder tippe auf ZUR\xC3\x9C" "CK.", "Aucun groupe. Attendez ou touchez RETOUR."));
        return 1;
    }
    if (!CtrUnionMsg_Active() || c->count != 0)
        return 0;
    c->cursor = 0;
    c->cols = 1;
    if (CtrText_WaitsForButton()) {
        snprintf(c->label[0], sizeof(c->label[0]), "%s", CTR_TR("OK", "OK", "OK", "OK"));
        c->count = 1;
    }
    return 1;
}

static int UnionMsgTap(void)
{
    return CtrUnionMsg_Active() && CtrFieldChoice_Count() == 0;
}

/* The Union Room's own screens that the upper screen keeps drawing, as in the game: the list of groups to join (its numbered places) and a
 * message alone (no rows under it). The lower screen shows them too, to touch. */
static int UnionTopLive(void)
{
    return CtrUnionGroups_Active() || (CtrUnionMsg_Active() && CtrFieldChoice_Count() == 0);
}
