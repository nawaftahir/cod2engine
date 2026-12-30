// original file name unknown
#include "stdafx.h"
#include "EffectsEdShared.h"

AppVars_t AppVars;

#include "GfxInterface.h"
#include "shader.h"

void Scene_ResetView() // original name unknown
{
	AppVars.camOffset[0] = 0.0f;
	AppVars.camOffset[1] = 0.0f;
	AppVars.camOffset[2] = -80.0f;
	AppVars.camAngles[0] = 0.0f;
	AppVars.camAngles[1] = 0.0f;
	AppVars.camAngles[2] = 0.0f;
	Gfx_ViewChanged();
}

void Scene_Shutdown() // original name unknown
{
	Material_FreeNames();
	GetEffectPlay()->Clear();
	Gfx_Shutdown();
}

void Scene_ReloadAssets() // original name unknown
{
	Material_FreeNames();
	GetEffectPlay()->PreReload();
	Gfx_Shutdown();
	Gfx_Init();
	GetEffectPlay()->PostReload();
}

static bool s_sceneBusy = false;

void Scene_Frame() // original name unknown
{
	if (!AppVars.bGfxInitialized || s_sceneBusy)
		return;

	s_sceneBusy = true;
	try
	{
		Gfx_UpdateView();
		GetEffectPlay()->Tick();
	}
	catch (const char *msg)
	{
		Scene_Shutdown();
		ErrorBox(msg);
	}
	s_sceneBusy = false;
}
