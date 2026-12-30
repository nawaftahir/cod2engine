#pragma once

// Header of a save file

#define SAVE_VERSION 153

enum SaveType
{
	SAVE_TYPE_INTERNAL = 0,
	SAVE_TYPE_AUTOSAVE = 1,
	SAVE_TYPE_CONSOLE = 2
};

struct SaveHeader
{
	int saveVersion;
	int gameCheckSum;
	int saveCheckSum;
	int saveId;
	bool isUsingScriptChecksum;
	bool isBadChecksum;
	int scrCheckSum[3];
	char mapName[256];
	char buildNumber[128];
	char changeList[128];
	char campaign[256];
	char screenShotName[64];
	char description[256];
	char filename[64];
	int health;
	int skill;
	bool internalSave;
	bool demoPlayback;
	qtime_t time;
	int bodySize;
	int bufLength;
};
