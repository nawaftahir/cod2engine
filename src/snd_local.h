#pragma once

#include "qcommon/qcommon.h"
#include "universal/com_sndalias.h"

enum snd_overlay_type_t
{
	SND_OVERLAY_NONE = 0,
	SND_OVERLAY_3D = 1,
	SND_OVERLAY_STREAM = 2,
	SND_OVERLAY_2D = 3
};

struct snd_background_info_t
{
	float goalvolume;
	float goalrate;
};

struct snd_channel_info_t
{
	int entnum;
	int entchannel;
	int startDelay;
	int looptime;
	int endtime;
	float basevolume;
	int baserate;
	float pitch;
	int srcChannelCount;
	const snd_alias_t *pAlias0;
	const snd_alias_t *pAlias1;
	float lerp;
	vec3_t org;
	vec3_t offset;
	byte paused;
	byte master;
	snd_alias_system_t system;
};

struct snd_enveffect
{
	int roomtype;
	float drylevel;
	float drygoal;
	float dryrate;
	float wetlevel;
	float wetgoal;
	float wetrate;
	byte active;
};

struct snd_listener
{
	struct orientation_t orient;
	int entnum;
	byte active;
};

struct snd_volume_info_t
{
	float volume;
	float goalvolume;
	float goalrate;
};

struct snd_channelvolgroup
{
	snd_volume_info_t channelvol[11];
	byte active;
};

struct snd_local_t
{
	byte Initialized2d;
	byte Initialized3d;
	byte paused;
	int playback_rate;
	int playback_bits;
	int playback_channels;
	float timescale;
	int pausetime;
	int cpu;
	struct { byte *buffer; int size; } restore;
	float volume;
	snd_volume_info_t mastervol;
#ifdef COD2SP
	snd_channelvolgroup channelVolGroups[5];
#else
	snd_channelvolgroup channelVolGroups[4];
#endif
	snd_channelvolgroup *channelvol;
	snd_background_info_t background[3];
	int ambient_track;
	float slaveLerp;
	snd_enveffect envEffects[3];
	snd_enveffect *effect;
	byte defaultPauseSettings[11];
	byte pauseSettings[11];
	snd_listener listeners[1];
	int time;
	int looptime;
	snd_channel_info_t chaninfo[53];
	int max_2D_channels;
	int max_3D_channels;
	int max_stream_channels;
};

struct snd_overlay_info_t
{
	const char *pszSampleName;
	float fBaseVolume;
	float fCurVolume;
	int dist;
	float fPitch;
};

struct snd_save_2D_sample_t
{
	float fraction;
	float pitch;
	float volume;
	float pan;
};

struct snd_save_3D_sample_t
{
	float fraction;
	float pitch;
	float volume;
	vec3_t org;
};

struct snd_save_stream_t
{
	float fraction;
	int rate;
	float basevolume;
	float volume;
	float pan;
	vec3_t org;
};
