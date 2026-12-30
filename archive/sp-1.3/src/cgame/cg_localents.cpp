#include "cg_local.h"

static ALIGNED(128) localEntity_t cg_localEntities[128];
localEntity_t cg_activeLocalEntities;
localEntity_t *cg_freeLocalEntities;

extern const dvar_t *cg_tracerLength;

extern void BG_EvaluateTrajectory(const trajectory_t *tr, int atTime, vec3_t result);
extern "C" vec_t Vec3NormalizeTo(const vec3_t v, vec3_t out);
extern void CG_DrawTracer(vec_t *start, vec_t *finish);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);

void CG_InitLocalEntities(void)
{
    int i;

    memset(cg_localEntities, 0, sizeof(cg_localEntities));

    cg_activeLocalEntities.next = &cg_activeLocalEntities;
    cg_activeLocalEntities.prev = &cg_activeLocalEntities;

    cg_freeLocalEntities = cg_localEntities;
    for (i = 0; i < 127; i++) {
        cg_localEntities[i].next = &cg_localEntities[i + 1];
    }
}

static void CG_FreeLocalEntity(localEntity_t *le)
{
    if (!le->prev) {
        Com_Error(ERR_DROP, "\025CG_FreeLocalEntity: not active");
    }

    le->prev->next = le->next;
    le->next->prev = le->prev;

    le->next = cg_freeLocalEntities;
    cg_freeLocalEntities = le;
}

localEntity_t *CG_AllocLocalEntity(void)
{
    localEntity_t *le;

    if (!cg_freeLocalEntities) {
        CG_FreeLocalEntity(cg_activeLocalEntities.prev);
    }

    le = cg_freeLocalEntities;
    cg_freeLocalEntities = cg_freeLocalEntities->next;

    memset(le, 0, sizeof(localEntity_t));

    le->next = cg_activeLocalEntities.next;
    le->prev = &cg_activeLocalEntities;
    cg_activeLocalEntities.next->prev = le;
    cg_activeLocalEntities.next = le;

    return le;
}

void CG_AddMovingTracer(localEntity_t *le)
{
    vec3_t start;
    vec3_t end;
    vec3_t dir;
    vec3_t delta;
    float dist;

    BG_EvaluateTrajectory(&le->pos, cg->time, start);

    Vec3NormalizeTo(le->pos.trDelta, dir);

    delta[0] = start[0] - le->pos.trBase[0];
    delta[1] = start[1] - le->pos.trBase[1];
    delta[2] = start[2] - le->pos.trBase[2];
    dist = le->tracerClipDist - (delta[0] * dir[0] + delta[1] * dir[1] + delta[2] * dir[2]);
    if (!(dist < cg_tracerLength->current.decimal)) {
        dist = cg_tracerLength->current.decimal;
    }

    end[0] = start[0] + dist * dir[0];
    end[1] = start[1] + dist * dir[1];
    end[2] = start[2] + dist * dir[2];

    CG_DrawTracer(start, end);
}

void CG_AddLocalEntities(void)
{
    localEntity_t *le;
    localEntity_t *next;

    for (le = cg_activeLocalEntities.prev; le != &cg_activeLocalEntities; le = next) {
        next = le->prev;

        if (cg->time >= le->endTime) {
            CG_FreeLocalEntity(le);
        } else {
            CG_AddMovingTracer(le);
        }
    }
}
