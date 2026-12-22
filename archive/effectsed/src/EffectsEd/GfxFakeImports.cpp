#include "stdafx.h"
#include <mmsystem.h>
#include "../src/qcommon/qcommon.h"
#include "../src/universal/com_memory.h"
#include "GfxInterface.h"

#include "../src/qcommon/com_bsp.h"
#include "../src/universal/q_shared.h"
// bsp file layout, as in com_bsp_load_obj.cpp
struct lump_t { int filelen; int fileofs; };
struct dheader_t { int ident; int version; lump_t lumps[39]; };
struct dplane_t { float normal[3]; float dist; };
#define LUMP_PLANES 4
#define PlaneTypeForNormal(x) (x[0] == 1.0 ? 0 : (x[1] == 1.0 ? 1 : (x[2] == 1.0 ? 2 : 3)))
static byte *cmod_base = NULL;
static int numplanes2 = 0;
static cplane_t *planes2 = NULL;

#line 19
void Renderer_Printf(int, const char *, ...)
{
}

int Renderer_Milliseconds()
{
	return timeGetTime();
}

int SEH_ReadCharFromString(char **text)
{
	assert(text);
	assert(*text);
	int letter = **text;
	if (letter)
		++*text;
	return letter;
}

void CL_UpdateDebugData()
{
}

void CL_FlushDebugData(int fromServer)
{
}

void StatMon_Warning(int type, int duration, const char *materialName)
{
}

void Cmd_AddCommand(const char *cmd_name, xcommand_t function)
{
}

void Cmd_RemoveCommand(const char *cmd_name)
{
}

int Cmd_Argc()
{
	return 0;
}

const char *Cmd_Argv(int arg)
{
	return "";
}

void Cbuf_ExecuteText(int exec_when, const char *text)
{
}

void Sys_DirectXFatalError()
{
	Com_Error(ERR_FATAL, "DirectX error during startup");
}

void Sys_ShowSplashWindow()
{
}

void Sys_HideSplashWindow()
{
}

void Sys_LoadingKeepAlive()
{
}

#line 106
void CM_SaveLump()
{
	assertFailMsg(0, "not handled");
}

#line 118
static void CMod_LoadPlanes(const lump_t *l)
{
	cplane_t *out;
	int i;
	char bits;
	dplane_t *in;
	int j;
	int count;

	in = (dplane_t *)(cmod_base + l->fileofs);
	if (l->filelen % sizeof(*in))
		Com_Error(ERR_DROP, "MOD_LoadBmodel: funny lump size");
	count = l->filelen / sizeof(*in);
	if (count < 1)
		Com_Error(ERR_DROP, "Map with no planes");
	planes2 = (cplane_t *)Hunk_Alloc(count * sizeof(*planes2));
	numplanes2 = count;

	for (i = 0, out = planes2; i < count; in++, out++, i++)
	{
		bits = 0;
		for (j = 0; j < 3; j++)
		{
			out->normal[j] = LittleFloat(FloatAsInt(in->normal[j]));
			if (out->normal[j] < 0)
				bits |= 1 << j;
		}
		out->dist = LittleFloat(FloatAsInt(in->dist));
		out->type = PlaneTypeForNormal(out->normal);
		out->signbits = bits;
	}
}

void CM_LoadBoxPlanes()
{
	assert(!cmod_base);
	dheader_t *header = (dheader_t *)Com_GetBspHeader(NULL, NULL);
	cmod_base = (byte *)header;
	CMod_LoadPlanes(&header->lumps[LUMP_PLANES]);
	cmod_base = NULL;
}


cplane_t *CM_GetPlaneNum(int planeNum)
{
	assert(planeNum >= 0 && planeNum < numplanes2);
	return &planes2[planeNum];
}

void CM_BoxTrace(float *out)
{
	memset(out, 0, 9 * sizeof(float));
	out[0] = 1.0f;
}

int CM_BoxSightTrace()
{
	return 0;
}

unsigned int Com_BlockChecksum(const void *buffer, int length)
{
	return 0;
}

#line 189
void CIN_UploadCinematic()
{
	assertFailMsg(0, "not handled");
}


int CIN_PlayCinematic()
{
	assertFailMsg(0, "not handled");
	return 0;
}


int CIN_RunCinematic()
{
	assertFailMsg(0, "not handled");
	return 2;
}


void CG_DObjCalcPose()
{
	assertFailMsg(0, "not handled");
}

void Renderer_LostVisuals()
{
}

float RefImport_ReturnFloat1(float x)
{
	return x;
}

float RefImport_ReturnFloat2(float x)
{
	return x;
}

float GetVirtualWidthFromRealWidth(float x)
{
	return x;
}

float RefImport_ReturnFloat3(float x)
{
	return x;
}

