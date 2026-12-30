#include "r_local.h"
#ifdef GFX_TOOLS
#include "gfx.h"
#endif
#include "rb_backend.h"
#include "r_permanent.h"
#include "r_image_registry.h"
#include <stdlib.h>

void RB_DrawStretchPic(const Material *material, float x, float y, float w, float h,
    float s0, float t0, float s1, float t1, unsigned int color
#ifdef GFX_TOOLS
    , GfxPrimStatsTarget statsTarget
#endif
    );
void RB_EndSurface();


static void RB_TouchImage(GfxImage *image)
{
    if (image->mapType == 3)
    {
        backEnd.currentFeedbackImage = image;
        RB_DrawStretchPic(rgp.feedbackReplaceMaterial, 0.0f, 0.0f, 8.0f, 8.0f,
            0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff
#ifdef GFX_TOOLS
            , GFX_PRIM_STATS_CODE
#endif
            );
        RB_EndSurface();
    }
}

static int RB_CompareTouchImages(const void *e0, const void *e1)
{
    const GfxImage *image0 = *(GfxImage *const *)e0;
    const GfxImage *image1 = *(GfxImage *const *)e1;
    if (!image1->semantic)
        return -1;
    if (!image0->semantic)
        return 1;
    int difference = image1->cardMemory.platform[0] - image0->cardMemory.platform[0];
    if (difference)
        return difference;
    return image0->semantic - image1->semantic;
}

void RB_TouchAllImages()
{
    ImageList list;
    R_GetImageList(&list);
    qsort(list.image, list.count, sizeof(list.image[0]), RB_CompareTouchImages);
    for (int index = 0; index < list.count; ++index)
    {
        GfxImage *image = list.image[index];
        if (!image->semantic)
            break;
        RB_TouchImage(image);
    }
    backEnd.currentFeedbackImage = 0;
}
