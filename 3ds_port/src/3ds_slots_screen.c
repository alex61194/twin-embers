/* The save-slot screen's logic and text (see include/3ds_slots_screen.h). ASCII only: the console font has no accents. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "3ds_lang.h"
#include "3ds_slots_screen.h"

enum { MODE_LIST, MODE_COPIES, MODE_ASK, MODE_MESSAGE };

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
    s->mode = MODE_MESSAGE;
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
        Message(s, CTR_TR("This slot has no backup copy yet.", "Esta ranura aun no tiene copia de seguridad.",
                          "Dieser Platz hat noch keine Sicherung.", "Cet emplacement n'a pas encore de copie."),
                CTR_TR("One is made each time the game starts.", "Se hace una cada vez que arranca el juego.",
                       "Eine entsteht bei jedem Spielstart.", "Une est faite a chaque demarrage."));
        return;
    }
    s->mode = MODE_COPIES;
    s->cursor = UsableCopy(&s->copy[0]) ? 0 : 1;
}

static void DoCopyToFree(CtrSlotsScreen *s)
{
    char from[256], to[256], text[CTR_SLOTS_COLS + 1];
    int free = -1, i;

    if (!s->slot[s->cursor].exists || !s->slot[s->cursor].valid)
    {
        Message(s, CTR_TR("There is no save to copy here.", "Aqui no hay partida que copiar.",
                          "Hier gibt es nichts zu kopieren.", "Il n'y a rien a copier ici."), NULL);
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
        Message(s, CTR_TR("All the slots are in use.", "Todas las ranuras estan en uso.",
                          "Alle Plaetze sind belegt.", "Tous les emplacements sont utilises."), NULL);
        return;
    }
    if (!CtrSlots_Path(s->dir, s->cursor + 1, from, sizeof(from)) || !CtrSlots_Path(s->dir, free + 1, to, sizeof(to))
        || !CtrSlots_Copy(from, to))
    {
        Message(s, CTR_TR("The copy failed. Nothing was changed.", "La copia fallo. No se cambio nada.",
                          "Kopieren fehlgeschlagen. Nichts geaendert.", "La copie a echoue. Rien n'a change."), NULL);
        return;
    }
    Refresh(s);
    snprintf(text, sizeof(text), CTR_TR("Copied to slot %d.", "Copiada en la ranura %d.", "Kopiert nach Platz %d.",
                                        "Copiee dans l'emplacement %d."), free + 1);
    s->cursor = free;
    Message(s, text, NULL);
}

static void DoRestore(CtrSlotsScreen *s, int slotIndex)
{
    char path[256], copy[300];

    if (!CtrSlots_Path(s->dir, slotIndex + 1, path, sizeof(path)) || !CopyPath(s, slotIndex + 1, s->copyChoice, copy, sizeof(copy))
        || !CtrSlots_Restore(path, copy))
    {
        Message(s, CTR_TR("The restore failed. Nothing was changed.", "No se pudo restaurar. No se cambio nada.",
                          "Wiederherstellen fehlgeschlagen.", "La restauration a echoue. Rien n'a change."), NULL);
        return;
    }
    Refresh(s);
    Message(s, CTR_TR("Done. The save you had before was kept", "Hecho. La partida anterior se guardo como",
                      "Fertig. Der alte Stand blieb erhalten als", "Termine. L'ancienne partie est gardee :"),
            "twinembers*.sav.before-restore-N");
}

void CtrSlotsScreen_Key(CtrSlotsScreen *s, CtrSlotsKey key)
{
    int slotIndex;

    switch (s->mode)
    {
    case MODE_MESSAGE:
        s->mode = MODE_LIST;
        s->cursor = s->cursor < CTR_SLOT_COUNT ? s->cursor : 0;
        return;
    case MODE_COPIES:
        slotIndex = s->lastTap - 1;      /* lastTap holds the slot being restored while in this mode */
        if (key == CTR_SLOTS_KEY_UP || key == CTR_SLOTS_KEY_DOWN)
        {
            int other = 1 - s->cursor;
            if (UsableCopy(&s->copy[other]))
                s->cursor = other;
        }
        else if (key == CTR_SLOTS_KEY_B)
        {
            s->mode = MODE_LIST;
            s->cursor = slotIndex;
        }
        else if (key == CTR_SLOTS_KEY_A)
        {
            s->copyChoice = s->cursor;
            s->mode = MODE_ASK;
        }
        return;
    case MODE_ASK:
        slotIndex = s->lastTap - 1;
        if (key == CTR_SLOTS_KEY_A)
            DoRestore(s, slotIndex);
        else if (key == CTR_SLOTS_KEY_B)
        {
            s->mode = MODE_COPIES;
            s->cursor = s->copyChoice;
        }
        if (s->mode == MODE_MESSAGE)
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
        if (s->mode == MODE_MESSAGE)
            s->cursor = s->lastTap - 1;
        break;
    default:
        break;
    }
}

void CtrSlotsScreen_TapRow(CtrSlotsScreen *s, int row)
{
    int slot = row - CTR_SLOTS_FIRST_ROW;

    if (s->mode == MODE_MESSAGE)
    {
        CtrSlotsScreen_Key(s, CTR_SLOTS_KEY_A);
        return;
    }
    if (s->mode != MODE_LIST || slot < 0 || slot >= CTR_SLOT_COUNT)
        return;
    if (s->cursor == slot && s->lastTap == slot + 1)
        CtrSlotsScreen_Key(s, CTR_SLOTS_KEY_A);
    s->cursor = slot;
    s->lastTap = slot + 1;
}

static void Put(char lines[CTR_SLOTS_ROWS][CTR_SLOTS_COLS + 1], int row, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
static bool sOverflow;      /* a line was longer than the screen: the test looks at it */

bool CtrSlotsScreen_Overflowed(void)
{
    return sOverflow;
}

static void Put(char lines[CTR_SLOTS_ROWS][CTR_SLOTS_COLS + 1], int row, const char *fmt, ...)
{
    va_list ap;
    char tmp[128];

    va_start(ap, fmt);
    vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    size_t n = strlen(tmp);

    if (n > CTR_SLOTS_COLS)
    {
        sOverflow = true;
        n = CTR_SLOTS_COLS;
    }
    memcpy(lines[row], tmp, n);
    lines[row][n] = 0;
}

static void Describe(const CtrSlotInfo *c, char *out, size_t size)
{
    if (!c->exists)
        snprintf(out, size, "%s", CTR_TR("(empty - new game)", "(vacia - partida nueva)", "(leer - neues Spiel)",
                                         "(vide - nouvelle partie)"));
    else if (!c->valid)
        snprintf(out, size, "%s", CTR_TR("(not a whole save)", "(archivo no valido)", "(ungueltige Datei)",
                                         "(fichier non valide)"));
    else if (!c->hasData)
        snprintf(out, size, "%s", CTR_TR("(empty - new game)", "(vacia - partida nueva)", "(leer - neues Spiel)",
                                         "(vide - nouvelle partie)"));
    else
        snprintf(out, size, "%-8s %4u:%02u", c->name, c->hours, c->minutes);
}

void CtrSlotsScreen_Render(const CtrSlotsScreen *s, char lines[CTR_SLOTS_ROWS][CTR_SLOTS_COLS + 1])
{
    char text[64];
    int i;

    memset(lines, 0, CTR_SLOTS_ROWS * (CTR_SLOTS_COLS + 1));
    Put(lines, 1, "%s", CTR_TR("            SAVE SLOTS", "         RANURAS DE PARTIDA", "           SPIELSTAENDE",
                               "        EMPLACEMENTS DE SAUVEGARDE"));
    if (s->mode == MODE_MESSAGE)
    {
        {
            int row = 8, m;

            for (m = 0; m < 2; ++m)
            {
                const char *p = s->message[m];

                while (*p && row < 26)
                {
                    size_t len = strlen(p), cut = len;

                    if (cut > CTR_SLOTS_COLS - 3)
                    {
                        cut = CTR_SLOTS_COLS - 3;
                        while (cut > 0 && p[cut] != ' ')
                            --cut;
                        if (cut == 0)
                            cut = CTR_SLOTS_COLS - 3;
                    }
                    Put(lines, row++, " %.*s", (int)cut, p);
                    p += cut;
                    while (*p == ' ')
                        ++p;
                }
                ++row;
            }
        }
        Put(lines, 28, " %s", CTR_TR("Press any button.", "Pulsa un boton.", "Beliebige Taste.", "Appuyez sur un bouton."));
        return;
    }
    if (s->mode == MODE_COPIES || s->mode == MODE_ASK)
    {
        Put(lines, 3, " %s %d", CTR_TR("Backup copies of slot", "Copias de la ranura", "Sicherungen von Platz",
                                        "Copies de l'emplacement"), s->lastTap);
        for (i = 0; i < 2; ++i)
        {
            if (UsableCopy(&s->copy[i]))
                snprintf(text, sizeof(text), "%-8s %4u:%02u", s->copy[i].name, s->copy[i].hours, s->copy[i].minutes);
            else
                snprintf(text, sizeof(text), "%s", CTR_TR("(none)", "(ninguna)", "(keine)", "(aucune)"));
            Put(lines, CTR_SLOTS_FIRST_ROW + i, "%c %s  %s", s->cursor == i ? '>' : ' ',
                i == 0 ? CTR_TR("Last start:  ", "Ultimo inicio:", "Letzter Start:", "Dernier debut: ")
                       : CTR_TR("Start before:", "Inicio previo:", "Davor:        ", "Avant:        "), text);
        }
        if (s->mode == MODE_ASK)
        {
            Put(lines, 9, " %s", CTR_TR("Put this copy in slot?", "Poner esta copia en la ranura?",
                                        "Diese Sicherung einsetzen?", "Mettre cette copie en place ?"));
            Put(lines, 10, " %s", CTR_TR("The save there now is NOT deleted:", "La partida actual NO se borra:",
                                         "Der jetzige Stand bleibt erhalten:", "La partie actuelle est gardee :"));
            Put(lines, 11, "   twinembers*.sav.before-restore-N");
            Put(lines, 28, " %s", CTR_TR("A: yes    B: no", "A: si    B: no", "A: ja    B: nein", "A: oui    B: non"));
        }
        else
            Put(lines, 28, " %s", CTR_TR("A: choose   B: back", "A: elegir   B: volver", "A: waehlen   B: zurueck",
                                         "A: choisir   B: retour"));
        return;
    }
    for (i = 0; i < CTR_SLOT_COUNT; ++i)
    {
        Describe(&s->slot[i], text, sizeof(text));
        Put(lines, CTR_SLOTS_FIRST_ROW + i, "%c %d  %s", s->cursor == i ? '>' : ' ', i + 1, text);
    }
    Put(lines, 12, " %s", CTR_TR("A  Play this slot", "A  Jugar esta ranura", "A  Diesen Platz spielen",
                                 "A  Jouer cet emplacement"));
    Put(lines, 13, " %s", CTR_TR("X  Copy it to a free slot", "X  Copiarla en una ranura libre",
                                 "X  In freien Platz kopieren", "X  La copier dans un emplacement libre"));
    Put(lines, 14, " %s", CTR_TR("Y  Restore a backup copy", "Y  Restaurar una copia de seguridad",
                                 "Y  Sicherung wiederherstellen", "Y  Restaurer une copie de secours"));
    Put(lines, 16, " %s", CTR_TR("Tap a slot = pick it, tap again = play.", "Toca = elegir, otra vez = jugar.",
                                 "Platz antippen; nochmal = spielen.", "Toucher = choisir, encore = jouer."));
    Put(lines, 28, " %s", CTR_TR("Nothing here deletes a save.", "Aqui no se borra ninguna partida.",
                                 "Hier wird nichts geloescht.", "Rien n'est supprime ici."));
}
