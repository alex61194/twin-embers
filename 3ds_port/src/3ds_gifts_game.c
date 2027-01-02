/* Mystery Gift's game side (3ds_gift_screen.h): which save is loaded, and handing a gift over with FireRed's own functions. Called from the
 * bottom screen between frames, and only lets a gift through while the player is walking the field with nothing else going on. */
#include "global.h"
#include "main.h"
#include "overworld.h"
#include "script.h"
#include "save.h"
#include "link.h"
#include "event_data.h"
#include "item.h"
#include "malloc.h"
#include "pokemon.h"
#include "pokedex.h"
#include "random.h"
#include "constants/flags.h"
#include "palette.h"
#include "constants/pokemon.h"

#include "3ds_gift_screen.h"

extern u32 gSaveCounter;                        /* save.c: one more with every full save written, read back with the save */
extern int CtrBottom_IsFieldCallback(void);     /* overworld.c (patch): the field's own callback2 */

static u32 TrainerId(void)
{
    const u8 *id = gSaveBlock2Ptr->playerTrainerId;

    return id[0] | id[1] << 8 | id[2] << 16 | (u32)id[3] << 24;
}

bool CtrGiftGame_Info(uint32_t *trainerId, uint32_t *saveCounter)
{
    if (gSaveBlock2Ptr == NULL)
        return false;
    *trainerId = TrainerId();
    *saveCounter = gSaveCounter;
    return true;
}

/* A personality that is shiny for this trainer: the game calls it shiny when the four halves xor under SHINY_ODDS (8). */
static u32 ShinyPersonality(u32 otId)
{
    u32 low = Random();

    return ((u32)(low ^ HIHALF(otId) ^ LOHALF(otId) ^ (Random() % 8)) << 16) | low;
}

static int GiveMon(const CtrGift *gift)
{
    struct Pokemon *mon;
    u8 held[2] = {(u8)gift->held, (u8)(gift->held >> 8)};
    u8 where;

    if (!FlagGet(FLAG_SYS_POKEMON_GET))
        return CTR_GIVE_TOO_SOON;
    if (gift->held && GetPocketByItemId(gift->held) == POCKET_KEY_ITEMS)
        return CTR_GIVE_REFUSED;
    mon = AllocZeroed(sizeof(struct Pokemon));
    if (mon == NULL)
        return CTR_GIVE_BUSY;
    if (gift->flags & CTR_GIFT_SHINY)
        CreateMon(mon, gift->value, gift->amount, 32, TRUE, ShinyPersonality(TrainerId()), OT_ID_PLAYER_ID, 0);
    else
        CreateMon(mon, gift->value, gift->amount, 32, FALSE, 0, OT_ID_PLAYER_ID, 0);
    SetMonData(mon, MON_DATA_HELD_ITEM, held);
    where = GiveMonToPlayer(mon);
    if (where == MON_GIVEN_TO_PARTY || where == MON_GIVEN_TO_PC)
    {
        u16 dex = SpeciesToNationalPokedexNum(gift->value);

        GetSetPokedexFlag(dex, FLAG_SET_SEEN);
        GetSetPokedexFlag(dex, FLAG_SET_CAUGHT);
    }
    Free(mon);
    return where == MON_GIVEN_TO_PARTY ? CTR_GIVE_PARTY : where == MON_GIVEN_TO_PC ? CTR_GIVE_PC : CTR_GIVE_BOX_FULL;
}

int CtrGiftGame_Give(const CtrGift *gift)
{
    if (gMain.callback1 != CB1_Overworld || !CtrBottom_IsFieldCallback() || ScriptContext_IsEnabled() || ArePlayerFieldControlsLocked()
        || gPaletteFade.active || gMain.inBattle || gReceivedRemoteLinkPlayers)
        return CTR_GIVE_BUSY;
    if (gift->kind == CTR_GIFT_POKEMON)
        return GiveMon(gift);
    if (GetPocketByItemId(gift->value) == POCKET_KEY_ITEMS)
        return CTR_GIVE_REFUSED;
    return AddBagItem(gift->value, gift->amount) ? CTR_GIVE_BAG : CTR_GIVE_BAG_FULL;
}
