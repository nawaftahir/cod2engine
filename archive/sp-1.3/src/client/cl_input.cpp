#include "client.h"
#include <math.h>

const dvar_t *cl_stanceHoldTime;
const dvar_t *cl_analog_attack_threshold;
// Unused.
const dvar_t *cl_upspeed;
const dvar_t *cl_forwardspeed;
const dvar_t *cl_sidespeed;
const dvar_t *cl_yawspeed;
const dvar_t *cl_pitchspeed;
const dvar_t *cl_anglespeedkey;
unsigned int frame_msec;
unsigned int old_com_frameTime;
// Unused; original name unknown.
int clInUnref1, clInUnref8, clInUnref9;
extern clientActive_t * const cl;
extern clientConnection_t * const clc;
extern const dvar_t *cl_freelook;
extern const dvar_t *cl_freemove;
extern dvar_t *cl_paused;
extern dvar_t *com_sv_running;
extern const dvar_t *cl_sensitivity;
extern const dvar_t *cl_mouseAccel;
extern const dvar_t *cl_showMouseRate;
extern const dvar_t *m_pitch;
extern const dvar_t *m_yaw;
extern const dvar_t *m_forward;
extern const dvar_t *m_side;
extern const dvar_t *m_filter;
extern int atoi(const char *nptr);
extern const char *Cmd_Argv( int arg );
extern void Com_Printf(const char *fmt, ...);
extern void Cmd_AddCommand(const char *cmd, void (*func)(void));
extern void Cmd_RemoveCommand(const char *cmd);
dvar_t *Dvar_RegisterBool(const char *dvarName, bool value, unsigned short flags);
extern dvar_t *Dvar_RegisterFloat(const char *dvarName, float value, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterInt(const char *dvarName, int value, int min, int max, unsigned short flags);
extern void SV_ExecuteClientCommand(const char *s);
extern void SV_ClientThink(usercmd_t *cmd);
extern int PM_IsBinocularsADS(const playerState_t *ps);
extern signed char ClampChar(int i);
extern float sqrtf(float x);
extern void IN_Frame(void);
extern struct clientStatic_t cls;
extern int com_frameTime;

extern void UI_MouseEvent(int dx, int dy);
static kbutton_t kb[27];

void IN_MLookDown(void);
void IN_CenterView(void);
void IN_KeyDown(kbutton_t *b);
void IN_KeyUp(kbutton_t *b);
void IN_UpDown(void);
void IN_UpUp(void);
void IN_LeftDown(void);
void IN_LeftUp(void);
void IN_RightDown(void);
void IN_RightUp(void);
void IN_ForwardDown(void);
void IN_ForwardUp(void);
void IN_BackDown(void);
void IN_BackUp(void);
void IN_LookupDown(void);
void IN_LookupUp(void);
void IN_LookdownDown(void);
void IN_LookdownUp(void);
void IN_MoveleftDown(void);
void IN_MoveleftUp(void);
void IN_MoverightDown(void);
void IN_MoverightUp(void);
void IN_SpeedDown(void);
void IN_SpeedUp(void);
void IN_StrafeDown(void);
void IN_StrafeUp(void);
void IN_Attack_Down(void);
void IN_Attack_Up(void);
void IN_Breath_Down(void);
void IN_Breath_Up(void);
void IN_MeleeBreath_Down(void);
void IN_MeleeBreath_Up(void);
void IN_Frag_Down(void);
void IN_Frag_Up(void);
void IN_Smoke_Down(void);
void IN_Smoke_Up(void);
void IN_Binoculars_Down(void);
void IN_Binoculars_Up(void);
void IN_BreathBinoculars_Down(void);
void IN_BreathBinoculars_Up(void);
void IN_Melee_Down(void);
void IN_Melee_Up(void);
void IN_Activate_Down(void);
void IN_Activate_Up(void);
void IN_Reload_Down(void);
void IN_Reload_Up(void);
void IN_UseReload_Down(void);
void IN_UseReload_Up(void);
void IN_LeanLeft_Down(void);
void IN_LeanLeft_Up(void);
void IN_LeanRight_Down(void);
void IN_LeanRight_Up(void);
void IN_Stance_Down(void);
void IN_Stance_Up(void);
void IN_ToggleADS(void);
void IN_LeaveADS(void);
void IN_LowerStance(void);
void IN_RaiseStance(void);
void IN_ToggleCrouch(void);
void IN_ToggleProne(void);
void IN_GoProne(void);
void IN_GoCrouch(void);
void IN_GoStandDown(void);
void IN_GoStandUp(void);
void CL_MouseEvent(const int dx, const int dy);
void CL_WritePacket(void);
void CL_InitInput(void);
void CL_ShutdownInput(void);
void CL_CmdButtons(usercmd_t *cmd);
void CL_MouseMove(usercmd_t *cmd);
void IN_DownDown(void);
void IN_DownUp(void);
void IN_Prone_Down(void);
void IN_Prone_Up(void);
void IN_MLookUp(void);
void CL_AdjustAngles(void);
void CL_KeyMove(usercmd_t *cmd);
usercmd_t CL_CreateCmd(void);
void CL_Input(void);

void IN_MLookDown(void)
{
    kb[13].active = 1;
}

void IN_MLookUp(void)
{
    kb[13].active = 0;
    if ((cl_freelook)->current.boolean == 0) {
        cl->viewangles[0] = -((float)cl->snap.ps.delta_angles[0] * 0.0054931640625f);
    }
}

void IN_KeyDown(kbutton_t *b)
{
    const char *keyText;
    int key;

    keyText = Cmd_Argv(1);
    key = keyText[0] ? atoi(keyText) : -1;

    if (key == b->down[0] || key == b->down[1]) {
        return;
    }

    if (!b->down[0]) {
        b->down[0] = key;
    } else if (!b->down[1]) {
        b->down[1] = key;
    } else {
        Com_Printf("Three keys down for a button!\n");
        return;
    }

    if (b->active) {
        return;
    }

    b->downtime = atoi(Cmd_Argv(2));
    b->active = 1;
    b->wasPressed = 1;
}

void IN_KeyUp(kbutton_t *b)
{
    int k;
    const char *c;
    unsigned int uptime;

    c = Cmd_Argv(1);
    if (c[0]) {
        k = atoi(c);
    } else {
        // typed manually at the console, assume for unsticking, so clear all
        b->down[0] = b->down[1] = 0;
        b->active = 0;
        return;
    }

    if (b->down[0] == k) {
        b->down[0] = 0;
    } else if (b->down[1] == k) {
        b->down[1] = 0;
    } else {
        return;     // key up without coresponding down (menu pass through)
    }
    if (b->down[0] || b->down[1]) {
        return;     // some other key is still holding it down
    }

    b->active = 0;

    // save timestamp for partial frame summing
    c = Cmd_Argv(2);
    uptime = atoi(c);
    if (uptime) {
        b->msec += uptime - b->downtime;
    } else {
        b->msec += frame_msec / 2;
    }

    b->active = 0;
}

float CL_KeyState(kbutton_t *key)
{
    int msec;

    msec = key->msec;
    key->msec = 0;

    if (key->active) {
        if (!key->downtime) {
            msec = com_frameTime;
        } else {
            msec += com_frameTime - key->downtime;
        }

        key->downtime = com_frameTime;
    }

    if (msec <= 0) {
        return 0.0f;
    }

    if (msec >= frame_msec) {
        return 1.0f;
    }

    return (float)msec / (float)frame_msec;
}

// unreferenced; name unknown
void IN_SetStanceFromKeys(void)
{
    if (!kb[25].active && !kb[11].active)
        legacyHacks->cl_stanceTemp = 0;
    else
        legacyHacks->cl_stanceTemp = 1;
}

void IN_UpDown(void)
{
    int *stance;

    IN_KeyDown(&kb[12]);
    if (kb[25].active || kb[11].active ) {
        return;
    }

    stance = &legacyHacks->cl_stance;
    if (*stance > 1) {
        *stance = 1;
    } else if (*stance > 0) {
        *stance = 0;
    } else {
        IN_KeyDown(&kb[10]);
    }
}

void IN_UpUp(void)
{
    IN_KeyUp(&kb[12]);
    IN_KeyUp(&kb[10]);
}
void IN_DownDown(void)
{
    IN_KeyDown(&kb[11]);
    if (kb[25].active || kb[11].active )
        legacyHacks->cl_stanceTemp = 1;
    else
        legacyHacks->cl_stanceTemp = 0;
}
void IN_DownUp(void)
{
    IN_KeyUp(&kb[11]);
    if (kb[25].active || kb[11].active )
        legacyHacks->cl_stanceTemp = 1;
    else
        legacyHacks->cl_stanceTemp = 0;
}
void IN_LeftDown(void)
{
    IN_KeyDown(kb);
}

void IN_LeftUp(void)
{
    IN_KeyUp(kb);
}

void IN_RightDown(void)
{
    IN_KeyDown(&kb[1]);
}

void IN_RightUp(void)
{
    IN_KeyUp(&kb[1]);
}

void IN_ForwardDown(void)
{
    IN_KeyDown(&kb[2]);
}

void IN_ForwardUp(void)
{
    IN_KeyUp(&kb[2]);
}

void IN_BackDown(void)
{
    IN_KeyDown(&kb[3]);
}

void IN_BackUp(void)
{
    IN_KeyUp(&kb[3]);
}

void IN_LookupDown(void)
{
    IN_KeyDown(&kb[4]);
}

void IN_LookupUp(void)
{
    IN_KeyUp(&kb[4]);
}

void IN_LookdownDown(void)
{
    IN_KeyDown(&kb[5]);
}

void IN_LookdownUp(void)
{
    IN_KeyUp(&kb[5]);
}

void IN_MoveleftDown(void)
{
    IN_KeyDown(&kb[6]);
}

void IN_MoveleftUp(void)
{
    IN_KeyUp(&kb[6]);
}

void IN_MoverightDown(void)
{
    IN_KeyDown(&kb[7]);
}

void IN_MoverightUp(void)
{
    IN_KeyUp(&kb[7]);
}

void IN_SpeedDown(void)
{
    IN_KeyDown(&kb[9]);
}

void IN_SpeedUp(void)
{
    IN_KeyUp(&kb[9]);
}

void IN_StrafeDown(void)
{
    IN_KeyDown(&kb[8]);
}

void IN_StrafeUp(void)
{
    IN_KeyUp(&kb[8]);
}

void IN_Attack_Down(void)
{
    IN_KeyDown(&kb[14]);
}

void IN_Attack_Up(void)
{
    IN_KeyUp(&kb[14]);
}

void IN_Breath_Down(void)
{
    IN_KeyDown(&kb[15]);
}

void IN_Breath_Up(void)
{
    IN_KeyUp(&kb[15]);
}

void IN_MeleeBreath_Down(void)
{
    IN_KeyDown(&kb[19]);
    IN_KeyDown(&kb[15]);
}
void IN_MeleeBreath_Up(void)
{
    IN_KeyUp(&kb[19]);
    IN_KeyUp(&kb[15]);
}
void IN_Frag_Down(void)
{
    IN_KeyDown(&kb[16]);
}

void IN_Frag_Up(void)
{
    IN_KeyUp(&kb[16]);
}

void IN_Smoke_Down(void)
{
    IN_KeyDown(&kb[17]);
}

void IN_Smoke_Up(void)
{
    IN_KeyUp(&kb[17]);
}

void IN_Binoculars_Down(void)
{
    IN_KeyDown(&kb[18]);
}

void IN_Binoculars_Up(void)
{
    IN_KeyUp(&kb[18]);
}

void IN_BreathBinoculars_Down(void)
{
    IN_KeyDown(&kb[15]);
    IN_KeyDown(&kb[18]);
}
void IN_BreathBinoculars_Up(void)
{
    IN_KeyUp(&kb[15]);
    IN_KeyUp(&kb[18]);
}
void IN_Melee_Down(void)
{
    IN_KeyDown(&kb[19]);
}

void IN_Melee_Up(void)
{
    IN_KeyUp(&kb[19]);
}

void IN_Activate_Down(void)
{
    IN_KeyDown(&kb[20]);
}

void IN_Activate_Up(void)
{
    IN_KeyUp(&kb[20]);
}

void IN_Reload_Down(void)
{
    IN_KeyDown(&kb[21]);
}

void IN_Reload_Up(void)
{
    IN_KeyUp(&kb[21]);
}

void IN_UseReload_Down(void)
{
    IN_KeyDown(&kb[22]);
}

void IN_UseReload_Up(void)
{
    IN_KeyUp(&kb[22]);
}

void IN_LeanLeft_Down(void)
{
    IN_KeyDown(&kb[23]);
}

void IN_LeanLeft_Up(void)
{
    IN_KeyUp(&kb[23]);
}

void IN_LeanRight_Down(void)
{
    IN_KeyDown(&kb[24]);
}

void IN_LeanRight_Up(void)
{
    IN_KeyUp(&kb[24]);
}
void IN_Prone_Down(void)
{
    IN_KeyDown(&kb[25]);
    if (kb[25].active || kb[11].active )
        legacyHacks->cl_stanceTemp = 1;
    else
        legacyHacks->cl_stanceTemp = 0;
}
void IN_Prone_Up(void)
{
    IN_KeyUp(&kb[25]);
    if (kb[25].active || kb[11].active )
        legacyHacks->cl_stanceTemp = 1;
    else
        legacyHacks->cl_stanceTemp = 0;
}

void IN_Stance_Down(void)
{

    if (kb[25].active || kb[11].active ) {
        return;
    }

    cl->stanceHeld = 1;
    cl->stancePosition = legacyHacks->cl_stance;
    cl->stanceTime = ((int)com_frameTime);
    if (cl->stancePosition != 1) {
        legacyHacks->cl_stance = 1;
    }
}

void IN_Stance_Up(void)
{
    if (kb[25].active || kb[11].active )
        return;
    if (cl->stanceHeld && cl->stancePosition == 1) {
        legacyHacks->cl_stance = 0;
    }
    cl->stanceHeld = 0;
}

// unreferenced; name unknown
void IN_Kb26_Down(void)
{
    IN_KeyDown(&kb[26]);
}

// unreferenced; name unknown
void IN_Kb26_Up(void)
{
    IN_KeyUp(&kb[26]);
}

void IN_CenterView(void)
{
    cl->viewangles[0] = -((float)cl->snap.ps.delta_angles[0] * 0.0054931640625f);
}

void IN_ToggleADS(void)
{
    cl->usingAds = (cl->usingAds == 0) ? 1 : 0;
}

void IN_LeaveADS(void)
{
    cl->usingAds = 0;
}

void IN_LowerStance(void)
{
    int *statePtr;
    int val;
    if (kb[25].active || kb[11].active )
        return;
    statePtr = &((LegacyHacks *)legacyHacks)->cl_stance;
    val = *statePtr;
    if (val < 1)
        *statePtr = 1;
    else if (val < 2)
        *statePtr = 2;
}

void IN_RaiseStance(void)
{
    if (kb[25].active != 0 || kb[11].active != 0 )
        return;
    int *stance = &legacyHacks->cl_stance;
    if (*stance > 1)
        *stance = 1;
    else if (*stance > 0)
        *stance = 0;
}

void IN_ToggleCrouch(void)
{
    if (kb[25].active != 0 || kb[11].active != 0 )
        return;
    int *stance = &legacyHacks->cl_stance;
    *stance = (*stance != 1) ? 1 : 0;
}

void IN_ToggleProne(void)
{
    if (kb[25].active != 0 || kb[11].active != 0 )
        return;
    int *stance = &legacyHacks->cl_stance;
    *stance = (*stance != 2) ? 2 : 0;
}

void IN_GoProne(void)
{
    if (kb[25].active != 0 || kb[11].active != 0 )
        return;
    legacyHacks->cl_stance = 2;
}

void IN_GoCrouch(void)
{
    if (kb[25].active != 0 || kb[11].active != 0 )
        return;
    legacyHacks->cl_stance = 1;
}

void IN_GoStandDown(void)
{
    int *stance;

    IN_KeyDown(&kb[12]);
    stance = &legacyHacks->cl_stance;
    if (!*stance) {
        IN_KeyDown(&kb[10]);
        return;
    }

    if (kb[25].active || kb[11].active ) {
        return;
    }

    *stance = 0;
}

void IN_GoStandUp(void)
{
    IN_KeyUp(&kb[12]);
    IN_KeyUp(&kb[10]);
}

void CL_AdjustAngles(void)
{
    float speed;

#define KB_AT(index) (&kb[(index)])

    if (KB_AT(9)->active) {
        speed = (float)cls.frametime * cl_anglespeedkey->current.decimal * 0.001f;
    } else {
        speed = (float)cls.frametime * 0.001f;
    }

    if (!KB_AT(8)->active) {
        cl->viewangles[1] -= CL_KeyState(KB_AT(1)) * speed * cl_yawspeed->current.decimal;
        cl->viewangles[1] += CL_KeyState(KB_AT(0)) * speed * cl_yawspeed->current.decimal;
    }
    cl->viewangles[0] -= CL_KeyState(KB_AT(4)) * speed * cl_pitchspeed->current.decimal;
    cl->viewangles[0] += CL_KeyState(KB_AT(5)) * speed * cl_pitchspeed->current.decimal;

#undef KB_AT
}

void CL_StanceButtonUpdate(void)
{

    if (cl->stanceHeld && (int)com_frameTime - cl->stanceTime >= cl_stanceHoldTime->current.integer) {
        if (cl->stancePosition == 2)
            legacyHacks->cl_stance = 0;
        else
            legacyHacks->cl_stance = 2;
        cl->stanceHeld = 0;
    }
}

void CL_KeyMove(usercmd_t *cmd)
{
    int *legacyStance;
    int side;
    int forward;

#define KB_AT(index) (&kb[(index)])

    if (KB_AT(25)->active || KB_AT(11)->active) {
        if (KB_AT(25)->active) {
            cmd->buttons |= 0x100;
            cmd->buttons &= ~0x200;
        } else {
            cmd->buttons |= 0x200;
            cmd->buttons &= ~0x100;
        }
        cmd->buttons |= 0x2000;
    } else {
        int clStance;
        CL_StanceButtonUpdate();
        clStance = legacyHacks->cl_stance;
        switch (clStance) {
        case 1:
            cmd->buttons |= 0x200;
            cmd->buttons &= ~0x100;
            break;
        case 2:
            cmd->buttons |= 0x100;
            cmd->buttons &= ~0x200;
            break;
        default:
            cmd->buttons &= ~0x300;
            break;
        }
        cmd->buttons &= ~0x2000;
    }

    if ((KB_AT(9)->active == (cl->usingAds == 0)) || PM_IsBinocularsADS(&cl->snap.ps)) {
        cmd->buttons |= 0x1000;
    } else {
        cmd->buttons &= ~0x1000;
    }

    side = 0;
    if (KB_AT(8)->active) {
        side += (int)(CL_KeyState(KB_AT(1)) * 127.0f);
        side += (int)(CL_KeyState(KB_AT(0)) * -127.0f);
    }

    side += (int)(CL_KeyState(KB_AT(7)) * 127.0f);
    side += (int)(CL_KeyState(KB_AT(6)) * -127.0f);

    forward = (int)(CL_KeyState(KB_AT(2)) * 127.0f);
    forward += (int)(CL_KeyState(KB_AT(3)) * -127.0f);

    cmd->forwardmove = ClampChar(forward);
    cmd->rightmove = ClampChar(side);

#undef KB_AT
}

bool CL_AllowInput(void)
{
    if (!com_sv_running->current.boolean)
        return true;
    if (cl_paused->current.integer == 1)
        return false;
    return true;
}

void CL_MouseEvent(int dx, int dy)
{
    if (cl->keyCatchers & 8) {
        UI_MouseEvent(dx, dy);
        return;
    }

    if (CL_AllowInput()) {
        cl->mouseDx[cl->mouseIndex] += dx;
        cl->mouseDy[cl->mouseIndex] += dy;
    }
}

void CL_MouseMove(usercmd_t *cmd)
{
    float mx, my;
    float accelSensitivity;
    float rate;
    float cap;
    float yaw, pitch;

    // allow mouse smoothing
    if (m_filter->current.boolean) {
        mx = (float)(cl->mouseDx[0] + cl->mouseDx[1]) * 0.5f;
        my = (float)(cl->mouseDy[0] + cl->mouseDy[1]) * 0.5f;
    } else {
        mx = (float)cl->mouseDx[cl->mouseIndex];
        my = (float)cl->mouseDy[cl->mouseIndex];
    }
    cl->mouseIndex ^= 1;
    cl->mouseDx[cl->mouseIndex] = 0;
    cl->mouseDy[cl->mouseIndex] = 0;

    if (frame_msec <= 0)
        return;

    rate = I_sqrt(mx * mx + my * my) / (float)frame_msec;
    accelSensitivity = rate * cl_mouseAccel->current.decimal + cl_sensitivity->current.decimal;
    accelSensitivity *= cl->cgameSensitivity;

    if (rate != 0.0f && cl_showMouseRate->current.boolean)
        Com_Printf("%f : %f\n", rate, accelSensitivity);

    if (cl->snap.ps.pm_flags & 0x8000)
        return;

    if (cl->snap.ps.eFlags & 0x300) {
        mx *= 2.5;
        my *= 2.0f;
    } else {
        mx *= accelSensitivity;
        my *= accelSensitivity;
    }

    if (!mx && !my)
        return;

    // add mouse X/Y movement to cmd
    if (kb[8].active) {
        cmd->rightmove = ClampChar(cmd->rightmove + I_fround(mx * m_side->current.decimal));
    } else {
        yaw = mx * m_yaw->current.decimal;
        if (cl->cgameMaxYawSpeed != 0.0f) {
            cap = (float)frame_msec * cl->cgameMaxYawSpeed * 0.001f;
            yaw = I_fmax(-cap, I_fmin(cap, yaw));
        }
        cl->viewangles[1] -= yaw;
    }

    if ((kb[13].active || cl_freelook->current.boolean) && !kb[8].active) {
        pitch = my * m_pitch->current.decimal;
        if (cl->cgameMaxPitchSpeed != 0.0f) {
            cap = (float)frame_msec * cl->cgameMaxPitchSpeed * 0.001f;
            pitch = I_fmax(-cap, I_fmin(cap, pitch));
        }
        cl->viewangles[0] += pitch;
    } else {
        cmd->forwardmove = ClampChar(cmd->forwardmove - I_fround(my * m_forward->current.decimal));
    }
}

void CL_UpdateCmdButton(int *buttons, int index, int bit)
{
    if (kb[index].active || kb[index].wasPressed)
        *buttons |= bit;
    kb[index].wasPressed = 0;
}

void CL_CmdButtons(usercmd_t *cmd)
{
    CL_UpdateCmdButton(&cmd->buttons, 14, 0x1);
    CL_UpdateCmdButton(&cmd->buttons, 15, 0x8000);
    CL_UpdateCmdButton(&cmd->buttons, 16, 0x10000);
    CL_UpdateCmdButton(&cmd->buttons, 17, 0x20000);
    CL_UpdateCmdButton(&cmd->buttons, 18, 0x4000);
    CL_UpdateCmdButton(&cmd->buttons, 19, 0x4);
    CL_UpdateCmdButton(&cmd->buttons, 20, 0x8);
    CL_UpdateCmdButton(&cmd->buttons, 21, 0x10);
    CL_UpdateCmdButton(&cmd->buttons, 22, 0x20);
    CL_UpdateCmdButton(&cmd->buttons, 23, 0x40);
    CL_UpdateCmdButton(&cmd->buttons, 24, 0x80);
    CL_UpdateCmdButton(&cmd->buttons, 25, 0x100);
    CL_UpdateCmdButton(&cmd->buttons, 26, 0x200);
    CL_UpdateCmdButton(&cmd->buttons, 10, 0x400);

    if (cl->cgameInShellshock)
        cmd->buttons |= 0x800;

    if (cl->snap.ps.pm_type == 2 || cl->snap.ps.pm_type == 3
        || ((cl->snap.ps.eFlags & 0x20000) && !(cl->snap.ps.eFlags & 0x80000)))
        CL_UpdateCmdButton(&cmd->buttons, 12, 0x400);
}

void CL_SetUsercmdButtonsWeapons(int buttons, int weapon, int offhand)
{
    if (!legacyHacks->cl_running)
        return;

    cl->bCmdForceValues = 1;
    cl->iForceButtons = buttons;
    cl->iForceWeapon = weapon;
    cl->forceOffhand = offhand;
}

static void CL_FinishMove(usercmd_t *cmd)
{
    int i;

    cmd->weapon = (byte)cl->cgameUserCmdValue;
    cmd->offHandIndex = (byte)cl->cgameUserHoldableValue;
    cmd->serverTime = cl->serverTime;

    for (i = 0; i < 3; ++i)
        cmd->angles[i] = ((int)(cl->viewangles[i] * 182.04444885253906f)) & 0xffff;

    cmd->gunPitch = cl->cgameGunPitch;
    cmd->gunYaw = cl->cgameGunYaw;
    cmd->gunXOfs = cl->cgameGunXOfs;
    cmd->gunYOfs = cl->cgameGunYOfs;
    cmd->gunZOfs = cl->cgameGunZOfs;

    if (cl->bCmdForceValues) {
        cmd->buttons = cl->iForceButtons;
        cmd->weapon = (byte)cl->iForceWeapon;
        cmd->offHandIndex = (byte)cl->forceOffhand;
        cl->bCmdForceValues = 0;
    }
}

usercmd_t CL_CreateCmd(void)
{
    usercmd_t cmd;
    vec3_t oldAngles;

    oldAngles[0] = cl->viewangles[0];
    oldAngles[1] = cl->viewangles[1];
    oldAngles[2] = cl->viewangles[2];

    CL_AdjustAngles();

    memset(&cmd, 0, sizeof(cmd));

    CL_CmdButtons(&cmd);
    CL_KeyMove(&cmd);
    CL_MouseMove(&cmd);

    if (cl->viewangles[0] - oldAngles[0] > 90.0f)
        cl->viewangles[0] = oldAngles[0] + 90.0f;
    else if (oldAngles[0] - cl->viewangles[0] > 90.0f)
        cl->viewangles[0] = oldAngles[0] - 90.0f;

    CL_FinishMove(&cmd);

    return cmd;
}

void CL_CreateNewCommands(void)
{
    usercmd_t cmd;
    int cmdNum;

    frame_msec = com_frameTime - old_com_frameTime;
    if (frame_msec > 200)
        frame_msec = 200;
    old_com_frameTime = com_frameTime;

    cmd = CL_CreateCmd();
    cl->cmdNumber++;
    cmdNum = cl->cmdNumber & 63;
    cl->cmds[cmdNum] = cmd;
}

void CL_WritePacket(void)
{
    int i;
    int count;
    int cmdNumber;
    usercmd_t *cmd;

    while (::clc->reliableAcknowledge != ::clc->reliableSequence) {
        ::clc->reliableAcknowledge++;
        SV_ExecuteClientCommand(::clc->reliableCommands[::clc->reliableAcknowledge & 0xff]);
    }

    cmdNumber = cl->cmdNumber;
    count = cl->cmdNumber - cl->cmdNumberAcknowledge;
    if (count > 32) {
        count = 32;
        Com_Printf("MAX_PACKET_USERCMDS\n");
    }

    for (i = 0; i < count; i++) {
        cmd = &cl->cmds[(cmdNumber - count + i + 1) & 63];
        if (!cl_freemove->current.integer)
            SV_ClientThink(cmd);
    }

    cl->cmdNumberAcknowledge = cmdNumber;
}

void CL_ClearClientCommandPacket(void)
{
    ::clc->reliableAcknowledge = ::clc->reliableSequence;
}

void CL_ClearClientThinkPacket(void)
{
    cl->cmdNumberAcknowledge = cl->cmdNumber;
}

void CL_Input(void)
{
    if (CL_AllowInput()) {
        IN_Frame();
        CL_CreateNewCommands();
    }
}

void CL_InitInput(void)
{
    Cmd_AddCommand("centerview", IN_CenterView);
    Cmd_AddCommand("+moveup", IN_UpDown);
    Cmd_AddCommand("-moveup", IN_UpUp);
    Cmd_AddCommand("+movedown", IN_DownDown);
    Cmd_AddCommand("-movedown", IN_DownUp);
    Cmd_AddCommand("+left", IN_LeftDown);
    Cmd_AddCommand("-left", IN_LeftUp);
    Cmd_AddCommand("+right", IN_RightDown);
    Cmd_AddCommand("-right", IN_RightUp);
    Cmd_AddCommand("+forward", IN_ForwardDown);
    Cmd_AddCommand("-forward", IN_ForwardUp);
    Cmd_AddCommand("+back", IN_BackDown);
    Cmd_AddCommand("-back", IN_BackUp);
    Cmd_AddCommand("+lookup", IN_LookupDown);
    Cmd_AddCommand("-lookup", IN_LookupUp);
    Cmd_AddCommand("+lookdown", IN_LookdownDown);
    Cmd_AddCommand("-lookdown", IN_LookdownUp);
    Cmd_AddCommand("+strafe", IN_StrafeDown);
    Cmd_AddCommand("-strafe", IN_StrafeUp);
    Cmd_AddCommand("+moveleft", IN_MoveleftDown);
    Cmd_AddCommand("-moveleft", IN_MoveleftUp);
    Cmd_AddCommand("+moveright", IN_MoverightDown);
    Cmd_AddCommand("-moveright", IN_MoverightUp);
    Cmd_AddCommand("+speed", IN_SpeedDown);
    Cmd_AddCommand("-speed", IN_SpeedUp);
    Cmd_AddCommand("+attack", IN_Attack_Down);
    Cmd_AddCommand("-attack", IN_Attack_Up);
    Cmd_AddCommand("+melee", IN_Melee_Down);
    Cmd_AddCommand("-melee", IN_Melee_Up);
    Cmd_AddCommand("+holdbreath", IN_Breath_Down);
    Cmd_AddCommand("-holdbreath", IN_Breath_Up);
    Cmd_AddCommand("+melee_breath", IN_MeleeBreath_Down);
    Cmd_AddCommand("-melee_breath", IN_MeleeBreath_Up);
    Cmd_AddCommand("+frag", IN_Frag_Down);
    Cmd_AddCommand("-frag", IN_Frag_Up);
    Cmd_AddCommand("+smoke", IN_Smoke_Down);
    Cmd_AddCommand("-smoke", IN_Smoke_Up);
    Cmd_AddCommand("+binoculars", IN_Binoculars_Down);
    Cmd_AddCommand("-binoculars", IN_Binoculars_Up);
    Cmd_AddCommand("+breath_binoculars", IN_BreathBinoculars_Down);
    Cmd_AddCommand("-breath_binoculars", IN_BreathBinoculars_Up);
    Cmd_AddCommand("+activate", IN_Activate_Down);
    Cmd_AddCommand("-activate", IN_Activate_Up);
    Cmd_AddCommand("+reload", IN_Reload_Down);
    Cmd_AddCommand("-reload", IN_Reload_Up);
    Cmd_AddCommand("+usereload", IN_UseReload_Down);
    Cmd_AddCommand("-usereload", IN_UseReload_Up);
    Cmd_AddCommand("+leanleft", IN_LeanLeft_Down);
    Cmd_AddCommand("-leanleft", IN_LeanLeft_Up);
    Cmd_AddCommand("+leanright", IN_LeanRight_Down);
    Cmd_AddCommand("-leanright", IN_LeanRight_Up);
    Cmd_AddCommand("+prone", IN_Prone_Down);
    Cmd_AddCommand("-prone", IN_Prone_Up);
    Cmd_AddCommand("+stance", IN_Stance_Down);
    Cmd_AddCommand("-stance", IN_Stance_Up);
    Cmd_AddCommand("+mlook", IN_MLookDown);
    Cmd_AddCommand("-mlook", IN_MLookUp);
    Cmd_AddCommand("toggleads", IN_ToggleADS);
    Cmd_AddCommand("leaveads", IN_LeaveADS);
    Cmd_AddCommand("lowerstance", IN_LowerStance);
    Cmd_AddCommand("raisestance", IN_RaiseStance);
    Cmd_AddCommand("togglecrouch", IN_ToggleCrouch);
    Cmd_AddCommand("toggleprone", IN_ToggleProne);
    Cmd_AddCommand("goprone", IN_GoProne);
    Cmd_AddCommand("gocrouch", IN_GoCrouch);
    Cmd_AddCommand("+gostand", IN_GoStandDown);
    Cmd_AddCommand("-gostand", IN_GoStandUp);

    cl_analog_attack_threshold = Dvar_RegisterFloat("cl_analog_attack_threshold", 0.8f, 0.0001f, 1.0f, 0x1000);
    cl_stanceHoldTime = Dvar_RegisterInt("cl_stanceHoldTime", 300, 0, 1000, 0x1000);
    cl_freemove = Dvar_RegisterInt("cl_freemove", 0, 0, 3, 0x1080);
}

void CL_ShutdownInput(void)
{
    Cmd_RemoveCommand("centerview");
    Cmd_RemoveCommand("+moveup");
    Cmd_RemoveCommand("-moveup");
    Cmd_RemoveCommand("+movedown");
    Cmd_RemoveCommand("-movedown");
    Cmd_RemoveCommand("+left");
    Cmd_RemoveCommand("-left");
    Cmd_RemoveCommand("+right");
    Cmd_RemoveCommand("-right");
    Cmd_RemoveCommand("+forward");
    Cmd_RemoveCommand("-forward");
    Cmd_RemoveCommand("+back");
    Cmd_RemoveCommand("-back");
    Cmd_RemoveCommand("+lookup");
    Cmd_RemoveCommand("-lookup");
    Cmd_RemoveCommand("+lookdown");
    Cmd_RemoveCommand("-lookdown");
    Cmd_RemoveCommand("+strafe");
    Cmd_RemoveCommand("-strafe");
    Cmd_RemoveCommand("+moveleft");
    Cmd_RemoveCommand("-moveleft");
    Cmd_RemoveCommand("+moveright");
    Cmd_RemoveCommand("-moveright");
    Cmd_RemoveCommand("+speed");
    Cmd_RemoveCommand("-speed");
    Cmd_RemoveCommand("+attack");
    Cmd_RemoveCommand("-attack");
    Cmd_RemoveCommand("+melee");
    Cmd_RemoveCommand("-melee");
    Cmd_RemoveCommand("+holdbreath");
    Cmd_RemoveCommand("-holdbreath");
    Cmd_RemoveCommand("+melee_breath");
    Cmd_RemoveCommand("-melee_breath");
    Cmd_RemoveCommand("+frag");
    Cmd_RemoveCommand("-frag");
    Cmd_RemoveCommand("+smoke");
    Cmd_RemoveCommand("-smoke");
    Cmd_RemoveCommand("+binoculars");
    Cmd_RemoveCommand("-binoculars");
    Cmd_RemoveCommand("+breath_binoculars");
    Cmd_RemoveCommand("-breath_binoculars");
    Cmd_RemoveCommand("+activate");
    Cmd_RemoveCommand("-activate");
    Cmd_RemoveCommand("+reload");
    Cmd_RemoveCommand("-reload");
    Cmd_RemoveCommand("+usereload");
    Cmd_RemoveCommand("-usereload");
    Cmd_RemoveCommand("+leanleft");
    Cmd_RemoveCommand("-leanleft");
    Cmd_RemoveCommand("+leanright");
    Cmd_RemoveCommand("-leanright");
    Cmd_RemoveCommand("+prone");
    Cmd_RemoveCommand("-prone");
    Cmd_RemoveCommand("+stance");
    Cmd_RemoveCommand("-stance");
    Cmd_RemoveCommand("+mlook");
    Cmd_RemoveCommand("-mlook");
    Cmd_RemoveCommand("toggleads");
    Cmd_RemoveCommand("leaveads");
    Cmd_RemoveCommand("lowerstance");
    Cmd_RemoveCommand("raisestance");
    Cmd_RemoveCommand("togglecrouch");
    Cmd_RemoveCommand("toggleprone");
    Cmd_RemoveCommand("goprone");
    Cmd_RemoveCommand("gocrouch");
    Cmd_RemoveCommand("+gostand");
    Cmd_RemoveCommand("-gostand");
}

void CL_ClearKeys(void)
{
    memset(kb, 0, sizeof(kb));
}
