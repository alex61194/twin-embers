/* Part of 3ds_video.c (included after DrawBuildLabel, whose fade it shares): the save's card over the top screen. */
/*
 * The save's card (3ds_save_card.h): while the title's main menu with a save is up, its picture covers the whole top
 * screen, 1:1 in the middle, and the 40 columns on either side are its own first and last columns (the plain red
 * ground) stretched. It follows the game's whole-screen fade as the build label does.
 */
static const uint16_t *sSaveCardPicture;
static unsigned sSaveCardGeneration, sSaveCardUploaded;
static C3D_Tex sSaveCardTex;
static bool sSaveCardReady, sSaveCardFailed;

void CtrVideo_SetSaveCard(const uint16_t *picture, unsigned generation)
{
    sSaveCardPicture = picture;
    sSaveCardGeneration = generation;
}

static bool SaveCardPrepare(void)
{
    if (sSaveCardFailed) return false;
    if (!sSaveCardReady)
    {
        if (!C3D_TexInit(&sSaveCardTex, 512, 256, GPU_RGB565)) { sSaveCardFailed = true; return false; }
        C3D_TexSetFilter(&sSaveCardTex, GPU_NEAREST, GPU_NEAREST);
        C3D_TexSetWrap(&sSaveCardTex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
        memset(sSaveCardTex.data, 0, sSaveCardTex.size);
        sSaveCardReady = true;
        sSaveCardUploaded = sSaveCardGeneration - 1;
    }
    if (sSaveCardUploaded != sSaveCardGeneration)
    {
        uint16_t *texels = (uint16_t *)sSaveCardTex.data;

        for (unsigned x = 0; x < CTR_SAVE_CARD_W; ++x)       /* the picture is the lower screen's order: a column at a time, from the bottom */
            for (unsigned y = 0; y < CTR_SAVE_CARD_H; ++y)
                texels[CtrVideo_Texel(x, y, 512)] = sSaveCardPicture[x * CTR_SAVE_CARD_H + (CTR_SAVE_CARD_H - 1 - y)];
        C3D_TexFlush(&sSaveCardTex);
        sSaveCardUploaded = sSaveCardGeneration;
    }
    return true;
}

static void DrawSaveCard(C3D_RenderTarget *target)
{
    const float top = 1.0f, bottom = 1.0f - CTR_SAVE_CARD_H / 256.0f, side = (400.0f - CTR_SAVE_CARD_W) / 2;
    const Tex3DS_SubTexture card = {CTR_SAVE_CARD_W, CTR_SAVE_CARD_H, 0.0f, top, CTR_SAVE_CARD_W / 512.0f, bottom};
    const Tex3DS_SubTexture left = {1, CTR_SAVE_CARD_H, 0.0f, top, 1 / 512.0f, bottom};
    const Tex3DS_SubTexture right = {1, CTR_SAVE_CARD_H, (CTR_SAVE_CARD_W - 1) / 512.0f, top, CTR_SAVE_CARD_W / 512.0f, bottom};
    C2D_ImageTint fade, *tint = NULL;
    uint16_t fadeTarget = 0;
    unsigned coeff;

    if (!sSaveCardPicture || !SaveCardPrepare())
        return;
    coeff = CtrGame_ScreenFade(&fadeTarget);
    if (coeff)
    {
        uint32_t rgb = CtrVideo_RGBA8(fadeTarget, true);

        C2D_PlainImageTint(&fade, C2D_Color32(rgb >> 24, rgb >> 16, rgb >> 8, 255), Min(coeff, 16u) / 16.0f);
        tint = &fade;
    }
    C2D_Prepare();
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    BlendForget();
    C2D_SceneBegin(target);
    C2D_ViewReset();
    Blend(5, false, false);
    C2D_DrawImageAt((C2D_Image){&sSaveCardTex, &left}, 0, 0, 0, tint, side, 1);
    C2D_DrawImageAt((C2D_Image){&sSaveCardTex, &card}, side, 0, 0, tint, 1, 1);
    C2D_DrawImageAt((C2D_Image){&sSaveCardTex, &right}, side + CTR_SAVE_CARD_W, 0, 0, tint, side, 1);
    C2D_Flush();
}
