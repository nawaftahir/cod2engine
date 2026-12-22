#include "stdafx.h"
#include "MediaStore.h"
#include "EffectsEdShared.h"

#include "../src/EffectsCore/FxTemplate.h"
#include <string>
#include <map>

// every registered handle and the name it was registered with
struct MediaInfo
{
	std::string name;
};

static std::map<unsigned int, MediaInfo> s_mediaNames;

static int Media_FindHandle(const char *name);
static void Media_SetName(unsigned int handle, const char *name);

const char *Media_GetName(unsigned int handle)
{
	std::map<unsigned int, MediaInfo>::iterator it;
	it = s_mediaNames.find(handle);
	if (it != s_mediaNames.end())
		return it->second.name.c_str();
	return "(unknown handle)";
}

int Media_Register(const char *name, int type)
{
	int handle;

#line 41
	assert(AppVars.bGfxInitialized);
	assert(re.Shutdown);
	assert(re.RegisterMaterial);
	assert(re.RegisterModel);

	if (*name == '/')
		name++;

	handle = Media_FindHandle(name);
	if (!handle)
	{
		switch (type)
		{
		case MEDIA_MATERIALS:
			handle = (int)re.RegisterMaterial(name, 0, 0);
			break;

		case MEDIA_MODELS:
			// xmodel names come with the "xmodel/" folder in front

			assert(Com_ValidXModelName( name ));
			handle = (int)FX_XModelPrecache(name + 7);
			if (!handle)
				return 0;
			break;

		default:
			assert(0);
			goto done;
		}
		Media_SetName(handle, name);
	}
done:
	return handle;
}

static void Media_SetName(unsigned int handle, const char *name)
{
	MediaInfo info;
	info.name = name;
	s_mediaNames[handle] = info;
}

void Media_ClearNames()
{
	s_mediaNames.clear();
}

static int Media_FindHandle(const char *name)
{
	for (std::map<unsigned int, MediaInfo>::iterator it = s_mediaNames.begin(); it != s_mediaNames.end(); it++)
	{
		if (it->second.name == name)
			return it->first;
	}
	return 0;
}
