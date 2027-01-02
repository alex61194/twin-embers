/* The save-slot screen's logic and its messages (see include/3ds_slots_screen.h). */
#include <stdio.h>
#include <string.h>

#include "3ds_lang.h"
#include "3ds_slots_screen.h"

static void Refresh(CtrSlotsScreen *s)
{
    char path[256];
    int i;

    for (i = 0; i < CTR_SLOT_COUNT; ++i)
    {
        if (!CtrSlots_Path(s->dir, i + 1, path, sizeof(path)) || !CtrSlots_Info(path, &s->slot[i]))
            memset(&s->slot[i], 0, sizeof(s->slot[i]));
    }
}

void CtrSlotsScreen_Init(CtrSlotsScreen *s, const char *dir)
{
    memset(s, 0, sizeof(*s));
    s->dir = dir;
    s->cursor = CtrSlots_Active(dir) - 1;
    Refresh(s);
}

static void Message(CtrSlotsScreen *s, const char *a, const char *b)
{
    snprintf(s->message[0], sizeof(s->message[0]), "%s", a);
    snprintf(s->message[1], sizeof(s->message[1]), "%s", b ? b : "");
    s->mode = CTR_SLOTS_MODE_MESSAGE;
}

static bool CopyPath(const CtrSlotsScreen *s, int slot, int which, char *out, size_t size)
{
    char base[256];

    if (!CtrSlots_Path(s->dir, slot, base, sizeof(base)))
        return false;
    return snprintf(out, size, which == 0 ? "%s.bak" : "%s.bak.prev", base) < (int)size;
}

static bool UsableCopy(const CtrSlotInfo *c)
{
    return c->exists && c->valid && c->hasData;
}

static void OpenCopies(CtrSlotsScreen *s)
{
    char path[300];
    int i;

    for (i = 0; i < 2; ++i)
    {
        if (!CopyPath(s, s->cursor + 1, i, path, sizeof(path)) || !CtrSlots_Info(path, &s->copy[i]))
            memset(&s->copy[i], 0, sizeof(s->copy[i]));
    }
    if (!UsableCopy(&s->copy[0]) && !UsableCopy(&s->copy[1]))
    {
        Message(s, CTR_TR("This slot has no backup copy yet.", "Esta ranura a\xC3\xBAn no tiene copia de seguridad.",
                          "Dieser Platz hat noch keine Sicherung.", "Cet emplacement n'a pas encore de copie."),
                CTR_TR("One is made each time the game starts.", "Se hace una cada vez que arranca el juego.",
                       "Eine entsteht bei jedem Spielstart.", "Une est faite \xC3\xA0 chaque d\xC3\xA9marrage."));
        return;
    }
    s->mode = CTR_SLOTS_MODE_COPIES;
    s->cursor = UsableCopy(&s->copy[0]) ? 0 : 1;
}

static void DoCopyToFree(CtrSlotsScreen *s)
{
    char from[256], to[256], text[64];
    int free = -1, i;

    if (!s->slot[s->cursor].exists || !s->slot[s->cursor].valid)
    {
        Message(s, CTR_TR("There is no save to copy here.", "Aqu\xC3\xAD no hay partida que copiar.",
                          "Hier gibt es nichts zu kopieren.", "Il n'y a rien \xC3\xA0 copier ici."), NULL);
        return;
    }
    for (i = 0; i < CTR_SLOT_COUNT; ++i)
        if (!s->slot[i].exists)
        {
            free = i;
            break;
        }
    if (free < 0)
    {
        Message(s, CTR_TR("All the slots are in use.", "Todas las ranuras est\xC3\xA1n en uso.",
                          "Alle Pl\xC3\xA4tze sind belegt.", "Tous les emplacements sont utilis\xC3\xA9s."), NULL);
        return;
    }
    if (!CtrSlots_Path(s->dir, s->cursor + 1, from, sizeof(from)) || !CtrSlots_Path(s->dir, free + 1, to, sizeof(to))
        || !CtrSlots_Copy(from, to))
    {
        Message(s, CTR_TR("The copy failed. Nothing was changed.", "La copia fall\xC3\xB3. No se cambi\xC3\xB3 nada.",
                          "Kopieren fehlgeschlagen. Nichts ge\xC3\xA4ndert.", "La copie a \xC3\xA9" "chou\xC3\xA9. Rien n'a chang\xC3\xA9."), NULL);
        return;
    }
    Refresh(s);
    snprintf(text, sizeof(text), CTR_TR("Copied to slot %d.", "Copiada en la ranura %d.", "Kopiert nach Platz %d.",
                                        "Copi\xC3\xA9" "e dans l'emplacement %d."), free + 1);
    s->cursor = free;
    Message(s, text, NULL);
}

static void DoRestore(CtrSlotsScreen *s, int slotIndex)
{
    char path[256], copy[300];

    if (!CtrSlots_Path(s->dir, slotIndex + 1, path, sizeof(path)) || !CopyPath(s, slotIndex + 1, s->copyChoice, copy, sizeof(copy))
        || !CtrSlots_Restore(path, copy))
    {
        Message(s, CTR_TR("The restore failed. Nothing was changed.", "No se pudo restaurar. No se cambi\xC3\xB3 nada.",
                          "Wiederherstellen fehlgeschlagen.", "La restauration a \xC3\xA9" "chou\xC3\xA9. Rien n'a chang\xC3\xA9."), NULL);
        return;
    }
    Refresh(s);
    Message(s, CTR_TR("Done. The save you had before was kept", "Hecho. La partida anterior se guard\xC3\xB3 como",
                      "Fertig. Der alte Stand blieb erhalten als", "Termin\xC3\xA9. L'ancienne partie est gard\xC3\xA9" "e :"),
            "twinembers*.sav.before-restore-N");
}

void CtrSlotsScreen_Key(CtrSlotsScreen *s, CtrSlotsKey key)
{
    int slotIndex;

    switch (s->mode)
    {
    case CTR_SLOTS_MODE_MESSAGE:
        s->mode = CTR_SLOTS_MODE_LIST;
        s->cursor = s->cursor < CTR_SLOT_COUNT ? s->cursor : 0;
        return;
    case CTR_SLOTS_MODE_COPIES:
        slotIndex = s->lastTap - 1;      /* lastTap holds the slot being restored while in this mode */
        if (key == CTR_SLOTS_KEY_UP || key == CTR_SLOTS_KEY_DOWN)
        {
            int other = 1 - s->cursor;
            if (UsableCopy(&s->copy[other]))
                s->cursor = other;
        }
        else if (key == CTR_SLOTS_KEY_B)
        {
            s->mode = CTR_SLOTS_MODE_LIST;
            s->cursor = slotIndex;
        }
        else if (key == CTR_SLOTS_KEY_A)
        {
            s->copyChoice = s->cursor;
            s->mode = CTR_SLOTS_MODE_ASK;
        }
        return;
    case CTR_SLOTS_MODE_ASK:
        slotIndex = s->lastTap - 1;
        if (key == CTR_SLOTS_KEY_A)
            DoRestore(s, slotIndex);
        else if (key == CTR_SLOTS_KEY_B)
        {
            s->mode = CTR_SLOTS_MODE_COPIES;
            s->cursor = s->copyChoice;
        }
        if (s->mode == CTR_SLOTS_MODE_MESSAGE)
            s->cursor = slotIndex;
        return;
    default:
        break;
    }
    switch (key)
    {
    case CTR_SLOTS_KEY_UP:
        s->cursor = (s->cursor + CTR_SLOT_COUNT - 1) % CTR_SLOT_COUNT;
        break;
    case CTR_SLOTS_KEY_DOWN:
        s->cursor = (s->cursor + 1) % CTR_SLOT_COUNT;
        break;
    case CTR_SLOTS_KEY_A:
    case CTR_SLOTS_KEY_START:
        if (s->slot[s->cursor].exists && !s->slot[s->cursor].valid)
        {
            Message(s, CTR_TR("This file is not a whole save.", "Este archivo no es una partida completa.",
                              "Diese Datei ist kein ganzer Spielstand.", "Ce fichier n'est pas une partie entiere."),
                    CTR_TR("Restore a backup copy with Y.", "Restaura una copia con Y.",
                           "Mit Y eine Sicherung holen.", "Restaurez une copie avec Y."));
            break;
        }
        s->done = true;
        s->chosen = s->cursor + 1;
        break;
    case CTR_SLOTS_KEY_X:
        DoCopyToFree(s);
        break;
    case CTR_SLOTS_KEY_Y:
        s->lastTap = s->cursor + 1;
        OpenCopies(s);
        if (s->mode == CTR_SLOTS_MODE_MESSAGE)
            s->cursor = s->lastTap - 1;
        break;
    default:
        break;
    }
}

void CtrSlotsScreen_Tap(CtrSlotsScreen *s, int row)
{
    if (s->mode == CTR_SLOTS_MODE_MESSAGE)
    {
        CtrSlotsScreen_Key(s, CTR_SLOTS_KEY_A);
        return;
    }
    if (s->mode == CTR_SLOTS_MODE_COPIES && row >= 0 && row < 2 && UsableCopy(&s->copy[row]))
    {
        s->cursor = row;
        CtrSlotsScreen_Key(s, CTR_SLOTS_KEY_A);
        return;
    }
    if (s->mode != CTR_SLOTS_MODE_LIST || row < 0 || row >= CTR_SLOT_COUNT)
        return;
    if (s->cursor == row && s->lastTap == row + 1)
        CtrSlotsScreen_Key(s, CTR_SLOTS_KEY_A);
    if (s->mode != CTR_SLOTS_MODE_LIST)
        return;
    s->cursor = row;
    s->lastTap = row + 1;
}
