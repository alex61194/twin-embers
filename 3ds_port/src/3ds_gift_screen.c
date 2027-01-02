#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "3ds_gift_screen.h"
#include "3ds_lang.h"

#define LANGUAGE CTR_TR("0", "1", "2", "3")[0] - '0'   /* the GIFT_REQ's language: English, Spanish, German, French */

static struct {
    bool on;
    uint8_t state;                  /* PT_GIFT_* */
    int count, sel;                 /* gifts of the list and the chosen one */
    CtrGift gifts[CTR_GIFT_MAX];
    CtrGiftLedger ledger;
    uint32_t trainer, counter;
    int held;                       /* the PT_GIFT_HIT_* the touch went down on, -1 none */
    bool inside;
    bool back;                      /* after a message's OK: to the list (false: close) */
    char message[3][PT_BAR_LEN];
} s = {.held = -1};
static char sDir[96] = "sdmc:/3ds/twinembers";

void CtrGiftScreen_SetDir(const char *dir)
{
    snprintf(sDir, sizeof(sDir), "%s", dir);
}

static void LedgerPath(char *out, size_t size)
{
    snprintf(out, size, "%s/gifts-%08lx.txt", sDir, (unsigned long)s.trainer);
}

static void LedgerLoad(void)
{
    char path[128], text[1024];
    FILE *f;
    size_t n = 0;

    LedgerPath(path, sizeof(path));
    f = fopen(path, "rb");
    if (f)
    {
        n = fread(text, 1, sizeof(text) - 1, f);
        fclose(f);
    }
    text[n] = 0;
    /* A ledger of this run holds what the file cannot say (`fresh`): keep those. */
    {
        CtrGiftLedger file;

        CtrGift_LedgerParse(&file, text);
        for (unsigned i = 0; i < s.ledger.count; ++i)
            if (s.ledger.taken[i].fresh)
                CtrGift_MarkTaken(&file, s.ledger.taken[i].id, s.ledger.taken[i].counter);
        s.ledger = file;
    }
}

static void LedgerStore(void)
{
    char path[128], text[1024];
    size_t n = CtrGift_LedgerFormat(&s.ledger, text, sizeof(text));
    FILE *f;

    if (!n)
        return;
    mkdir(sDir, 0777);
    LedgerPath(path, sizeof(path));
    f = fopen(path, "wb");
    if (!f)
        return;
    fwrite(text, 1, n, f);
    fclose(f);
}

static void Say(bool back, const char *one, const char *two, const char *three)
{
    s.state = PT_GIFT_MESSAGE;
    s.back = back;
    snprintf(s.message[0], PT_BAR_LEN, "%s", one);
    snprintf(s.message[1], PT_BAR_LEN, "%s", two);
    snprintf(s.message[2], PT_BAR_LEN, "%s", three);
}

static bool Taken(int i)
{
    return CtrGift_Taken(&s.ledger, s.gifts[i].id, s.counter);
}

void CtrGiftScreen_Open(void)
{
    uint32_t trainer, counter;

    if (s.on)
        return;
    if (!CtrGiftGame_Info(&trainer, &counter))
        return;
    if (trainer != s.trainer)
        memset(&s.ledger, 0, sizeof(s.ledger));     /* another save's */
    s.trainer = trainer;
    s.counter = counter;
    s.on = true;
    s.held = -1;
    s.count = s.sel = 0;
    s.state = PT_GIFT_WAIT;
    if (!CtrGiftNet_Start((uint8_t)(LANGUAGE)))
        Say(false, CTR_TR("Gifts need a relay.", "Hace falta un servidor", "Dazu braucht es ein Relay.", "Il faut un serveur relais."),
            CTR_TR("See online.cfg.", "de enlace (online.cfg).", "Siehe online.cfg.", "Voir online.cfg."), "");
}

bool CtrGiftScreen_On(void)
{
    return s.on;
}

void CtrGiftScreen_Close(void)
{
    if (!s.on)
        return;
    if (s.state == PT_GIFT_WAIT)
        CtrGiftNet_Cancel();
    s.on = false;
    s.held = -1;
}

void CtrGiftScreen_Tick(void)
{
    uint8_t body[1 + CTR_GIFT_MAX * CTR_GIFT_BYTES];
    size_t len = 0;
    int r;

    if (!s.on || s.state != PT_GIFT_WAIT)
        return;
    r = CtrGiftNet_Poll(body, sizeof(body), &len);
    if (r == CTR_GIFT_NET_WAIT)
        return;
    if (r == CTR_GIFT_NET_LIST)
    {
        s.count = CtrGift_Decode(body, len, s.gifts);
        LedgerLoad();
        if (!s.count)
        {
            Say(false, CTR_TR("There are no gifts", "Ahora mismo no hay", "Zurzeit gibt es", "Aucun cadeau"),
                CTR_TR("right now.", "regalos.", "keine Geschenke.", "pour le moment."), "");
            return;
        }
        s.state = PT_GIFT_LIST;
        s.sel = 0;
        for (int i = 0; i < s.count; ++i)
            if (!Taken(i))
            {
                s.sel = i;
                break;
            }
    }
    else if (r == CTR_GIFT_NET_NO_ANSWER)
        Say(false, CTR_TR("This relay does not", "Este servidor no", "Dieses Relay verteilt", "Ce serveur ne"),
            CTR_TR("hand out gifts.", "reparte regalos.", "keine Geschenke.", "distribue pas de cadeaux."), "");
    else
        Say(false, CTR_TR("Could not reach the", "No se pudo conectar", "Das Relay ist nicht", "Serveur relais"),
            CTR_TR("relay. Check Wi-Fi.", "con el servidor.", "erreichbar.", "injoignable."), "");
}

static void Take(void)
{
    const CtrGift *g = &s.gifts[s.sel];
    uint32_t trainer, counter;
    int r;

    if (!CtrGiftGame_Info(&trainer, &counter) || trainer != s.trainer)
        return;
    s.counter = counter;
    if (Taken(s.sel))
        return;
    r = CtrGiftGame_Give(g);
    if (r == CTR_GIVE_PARTY || r == CTR_GIVE_PC || r == CTR_GIVE_BAG)
    {
        CtrGift_MarkTaken(&s.ledger, g->id, counter);
        LedgerStore();
        Say(true, CTR_TR("Gift received!", "\xC2\xA1Regalo recibido!", "Geschenk erhalten!", "Cadeau re\xC3\xA7u !"),
            r == CTR_GIVE_PARTY ? CTR_TR("It joined your party.", "Se ha unido a tu equipo.", "Jetzt in deinem Team.", "Il rejoint votre \xC3\xA9quipe.")
            : r == CTR_GIVE_PC  ? CTR_TR("It was sent to the PC.", "Se ha enviado al PC.", "Wurde in den PC gelegt.", "Envoy\xC3\xA9 au PC.")
                                : CTR_TR("It is in your Bag.", "Est\xC3\xA1 en tu Mochila.", "Liegt in deinem Beutel.", "Il est dans votre Sac."),
            CTR_TR("Save your game!", "\xC2\xA1Guarda la partida!", "Speichere das Spiel!", "Sauvegardez !"));
    }
    else if (r == CTR_GIVE_BAG_FULL)
        Say(true, CTR_TR("Your Bag is full.", "La Mochila est\xC3\xA1 llena.", "Dein Beutel ist voll.", "Votre Sac est plein."), "", "");
    else if (r == CTR_GIVE_BOX_FULL)
        Say(true, CTR_TR("Party and PC are full.", "Equipo y PC llenos.", "Team und PC sind voll.", "\xC3\x89quipe et PC pleins."), "", "");
    else if (r == CTR_GIVE_TOO_SOON)
        Say(true, CTR_TR("Get your first", "Primero consigue tu", "Hol dir zuerst dein", "Obtenez d'abord"),
            CTR_TR("Pok\xC3\xA9mon first.", "primer Pok\xC3\xA9mon.", "erstes Pok\xC3\xA9mon.", "votre premier Pok\xC3\xA9mon."), "");
    else if (r == CTR_GIVE_BUSY)
        Say(true, CTR_TR("Not right now: finish", "Ahora no: termina lo", "Jetzt nicht: beende erst,", "Pas maintenant :"),
            CTR_TR("what you are doing.", "que est\xC3\xA1s haciendo.", "was du gerade tust.", "terminez d'abord."), "");
    else
        Say(true, CTR_TR("This gift cannot be", "Este regalo no se", "Dieses Geschenk geht", "Ce cadeau ne peut"),
            CTR_TR("given.", "puede entregar.", "nicht.", "pas \xC3\xAAtre donn\xC3\xA9."), "");
}

static void Press(int hit)
{
    int base = s.sel / PT_GIFT_ROWS * PT_GIFT_ROWS;

    if (s.state == PT_GIFT_WAIT)
    {
        if (hit == PT_GIFT_HIT_CANCEL)
            CtrGiftScreen_Close();
    }
    else if (s.state == PT_GIFT_MESSAGE)
    {
        if (hit != PT_GIFT_HIT_OK)
            return;
        if (s.back)
            s.state = PT_GIFT_LIST;
        else
            CtrGiftScreen_Close();
    }
    else if (hit >= PT_GIFT_HIT_CARD && hit < PT_GIFT_HIT_CARD + PT_GIFT_ROWS)
    {
        if (base + hit < s.count)
            s.sel = base + hit;
    }
    else if (hit == PT_GIFT_HIT_TAKE)
        Take();
    else if (hit == PT_GIFT_HIT_BACK)
        CtrGiftScreen_Close();
    else if (hit == PT_GIFT_HIT_MORE && s.count > PT_GIFT_ROWS)
        s.sel = base + PT_GIFT_ROWS < s.count ? base + PT_GIFT_ROWS : 0;
}

void CtrGiftScreen_Touch(int touchDown, int touchActive, int hit)
{
    if (!s.on)
        return;
    if (touchDown)
    {
        s.held = hit;
        s.inside = hit >= 0;
        return;
    }
    if (s.held < 0)
        return;
    if (touchActive)
    {
        s.inside = hit == s.held;
        return;
    }
    hit = s.held;
    s.held = -1;
    if (s.inside)
        Press(hit);
}

void CtrGiftScreen_Fill(CtrPokeTouchGift *v, char bar[3][PT_BAR_LEN])
{
    int base = s.sel / PT_GIFT_ROWS * PT_GIFT_ROWS;

    memset(v, 0, sizeof(*v));
    v->pressed = -1;
    if (!s.on)
        return;
    v->on = 1;
    v->state = s.state;
    v->pressed = (int8_t)(s.held >= 0 && s.inside ? s.held : -1);
    snprintf(bar[0], PT_BAR_LEN, "%s", CTR_TR("Mystery gift", "Regalo misterioso", "Geheimgeschenk", "Cadeau myst\xC3\xA8re"));
    bar[1][0] = bar[2][0] = 0;
    if (s.state == PT_GIFT_WAIT)
        snprintf(v->message[0], PT_BAR_LEN, "%s", CTR_TR("Connecting to the relay...", "Conectando con el servidor...", "Verbinde mit dem Relay...", "Connexion au serveur..."));
    else if (s.state == PT_GIFT_MESSAGE)
        memcpy(v->message, s.message, sizeof(v->message));
    else
    {
        const CtrGift *g = &s.gifts[s.sel];

        v->pages = (uint8_t)((s.count + PT_GIFT_ROWS - 1) / PT_GIFT_ROWS);
        v->page = (uint8_t)(base / PT_GIFT_ROWS);
        v->count = (uint8_t)(s.count - base > PT_GIFT_ROWS ? PT_GIFT_ROWS : s.count - base);
        v->sel = (uint8_t)(s.sel - base);
        v->canTake = (uint8_t)!Taken(s.sel);
        for (int i = 0; i < v->count; ++i)
        {
            v->taken[i] = (uint8_t)Taken(base + i);
            v->pokemon[i] = s.gifts[base + i].kind == CTR_GIFT_POKEMON;
            v->shiny[i] = v->pokemon[i] && (s.gifts[base + i].flags & CTR_GIFT_SHINY) != 0;
            v->amount[i] = s.gifts[base + i].amount;
            v->value[i] = s.gifts[base + i].value;
            snprintf(v->title[i], PT_GIFT_TITLE, "%s", s.gifts[base + i].title);
        }
        if (g->kind == CTR_GIFT_POKEMON)
            snprintf(bar[1], PT_BAR_LEN, CTR_TR("Pok\xC3\xA9mon, Lv. %u%s.", "Pok\xC3\xA9mon, Nv. %u%s.", "Pok\xC3\xA9mon, Lv. %u%s.", "Pok\xC3\xA9mon, N. %u%s."),
                     g->amount, g->flags & CTR_GIFT_SHINY ? CTR_TR(", shiny", ", variocolor", ", schillernd", ", chromatique") : "");
        else
            snprintf(bar[1], PT_BAR_LEN, CTR_TR("Item, x%u.", "Objeto, x%u.", "Item, x%u.", "Objet, x%u."), g->amount);
    }
}
