// Delayed draw groups.
#include "gfx.h"
#include "r_names.h"


struct GfxDrawGroupState
{
	bool isIssuingGlue;
	int begin;
	int perView[1];
	int end;
};

GfxDrawGroupState delayedGroup[R_DRAWGROUP_COUNT] = { 0 };

int R_BeginDelayedDrawing();
void R_EndDelayedDrawing(int marker);
void R_IssueDelayedDrawing(int marker);

void R_InitDrawGroups()
{
	int group;
	int viewIndex;

	for (group = 0; group != R_DRAWGROUP_COUNT; ++group)
	{
		delayedGroup[group].isIssuingGlue = false;
		delayedGroup[group].begin = R_DELAYED_MARKER_NONE;
		for (viewIndex = 0; viewIndex < 1; ++viewIndex)
			delayedGroup[group].perView[viewIndex] = R_DELAYED_MARKER_NONE;
		delayedGroup[group].end = R_DELAYED_MARKER_NONE;
	}
}


int R_BeginDrawGroupSection(int group)
{
	assertInt( group >= 0 && group < R_DRAWGROUP_COUNT, group );
	assert( !delayedGroup[group].isIssuingGlue );
	if (delayedGroup[group].begin != R_DELAYED_MARKER_NONE)
		return 1;
	delayedGroup[group].isIssuingGlue = true;
	delayedGroup[group].begin = R_BeginDelayedDrawing();
	return 0;
}






void R_BeginDrawGroupLoop(int group, int viewIndex)
{
	assertInt( group >= 0 && group < R_DRAWGROUP_COUNT, group );
	assertInt( viewIndex >= 0 && viewIndex < 1, viewIndex );
	assert( delayedGroup[group].perView[viewIndex] == R_DELAYED_MARKER_NONE );
	if (delayedGroup[group].isIssuingGlue)
	{
		R_EndDelayedDrawing(delayedGroup[group].begin);
		delayedGroup[group].isIssuingGlue = false;
	}
	delayedGroup[group].perView[viewIndex] = R_BeginDelayedDrawing();
}






int R_EndDrawGroupLoop(int group, int viewIndex)
{
	assertInt( group >= 0 && group < R_DRAWGROUP_COUNT, group );
	assertInt( viewIndex >= 0 && viewIndex < 1, viewIndex );
	assert( !delayedGroup[group].isIssuingGlue );
	if (delayedGroup[group].perView[viewIndex] != R_DELAYED_MARKER_NONE)
		R_EndDelayedDrawing(delayedGroup[group].perView[viewIndex]);
	if (delayedGroup[group].end != R_DELAYED_MARKER_NONE)
		return 1;
	delayedGroup[group].isIssuingGlue = true;
	delayedGroup[group].end = R_BeginDelayedDrawing();
	return 0;
}







void R_EndDrawGroupSection(int group)
{
	assertInt( group >= 0 && group < R_DRAWGROUP_COUNT, group );
	if (delayedGroup[group].isIssuingGlue)
	{
		R_EndDelayedDrawing(delayedGroup[group].end);
		delayedGroup[group].isIssuingGlue = false;
	}
}





void R_IssueDrawGroups()
{
	int group;
	int viewIndex;

	for (group = 0; group != R_DRAWGROUP_COUNT; ++group)
	{
		assert( !delayedGroup[group].isIssuingGlue );
		if (delayedGroup[group].begin != R_DELAYED_MARKER_NONE)
		{
			R_IssueDelayedDrawing(delayedGroup[group].begin);
			delayedGroup[group].begin = R_DELAYED_MARKER_NONE;
		}
		for (viewIndex = 0; viewIndex < 1; ++viewIndex)
		{
			if (delayedGroup[group].perView[viewIndex] != R_DELAYED_MARKER_NONE)
			{
				R_IssueDelayedDrawing(delayedGroup[group].perView[viewIndex]);
				delayedGroup[group].perView[viewIndex] = R_DELAYED_MARKER_NONE;
			}
		}
		if (delayedGroup[group].end != R_DELAYED_MARKER_NONE)
		{
			R_IssueDelayedDrawing(delayedGroup[group].end);
			delayedGroup[group].end = R_DELAYED_MARKER_NONE;
		}
	}
}
