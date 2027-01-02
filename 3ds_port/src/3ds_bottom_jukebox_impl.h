/* Part of 3ds_bottom.c: the names and the picture of OPTIONS' Jukebox page when it lists the cries (the tunes' titles are CtrOptions_Fill's). */
extern int CtrJukebox_CrySpecies(int national);         /* 3ds_game_bridge.c */

static void JukeboxFill(CtrPokeTouchJuke *j)
{
    int first = CtrPokeTouch_JukeFirst(j->value, j->count);

    if (!j->on || !j->list)
        return;
    for (int i = 0; i < PT_JUKE_ROWS && first + i < j->count; ++i) {
        char name[24] = "";

        CtrBottomDex_Name((unsigned)CtrJukebox_CrySpecies(first + i + 1), name, (int)sizeof(name));
        CtrTextCase(name);
        snprintf(j->name[i], sizeof(j->name[i]), "%03d %s", first + i + 1, name);
    }
    j->mon.species = (uint16_t)CtrJukebox_CrySpecies(j->value + 1);
}
