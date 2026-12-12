#include "stdafx.h"
#include "refexport.h"
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "../src/universal/assertive.h"



#include "../src/universal/com_math.h"





static vec3_t s_pointvecs[8192]; static int s_num_points, s_check_point;
#line 31
void Pointfile_Delete(void)
{
	char name[1024];
	strcpy(name, currentmap);
	{
		int length = (int)strlen(name) - 1;
		while (length > 0) {
			if (name[length] == '.') break;
			--length;
			if (name[length] == '/') goto extension_done;
		}
		if (length) name[length] = 0;
	}
extension_done:
	strcat(name, ".lin");
	remove(name);
}
void Pointfile_Next(void)
{
    vec3_t dir;
    if (s_check_point >= s_num_points - 2)
    {
        Sys_Status("End of pointfile", 0);
        return;
    }
    s_check_point++;
    VectorCopy(s_pointvecs[s_check_point], g_pParentWnd->GetCamera()->Camera().origin);
    VectorCopy(s_pointvecs[s_check_point], g_pParentWnd->GetXYWnd()->GetOrigin());
    VectorSubtract(s_pointvecs[s_check_point + 1], g_pParentWnd->GetCamera()->Camera().origin, dir);
    Vec3Normalize(dir);
    g_pParentWnd->GetCamera()->Camera().angles[1] = (float)((float)atan2(dir[1], dir[0]) * 180.0f / 3.14159);
    g_pParentWnd->GetCamera()->Camera().angles[0] = (float)((float)asin(dir[2]) * 180.0f / 3.14159);
    g_nUpdateBits |= -1;
}
void Pointfile_Prev(void)
{
    vec3_t dir;
    if (s_check_point == 0)
    {
        Sys_Status("Start of pointfile", 0);
        return;
    }
    s_check_point--;
    VectorCopy(s_pointvecs[s_check_point], g_pParentWnd->GetCamera()->Camera().origin);
    VectorCopy(s_pointvecs[s_check_point], g_pParentWnd->GetXYWnd()->GetOrigin());
    VectorSubtract(s_pointvecs[s_check_point + 1], g_pParentWnd->GetCamera()->Camera().origin, dir);
    Vec3Normalize(dir);
    g_pParentWnd->GetCamera()->Camera().angles[1] = (float)((float)atan2(dir[1], dir[0]) * 180.0f / 3.14159);
    g_pParentWnd->GetCamera()->Camera().angles[0] = (float)((float)asin(dir[2]) * 180.0f / 3.14159);
    g_nUpdateBits |= -1;
}
#line 59
void Pointfile_Check(void)
{
	char name[1024];
	FILE *f;
	vec3_t v;
	strcpy(name, currentmap);
	{
		int length = (int)strlen(name) - 1;
		while (length > 0) {
			if (name[length] == '.') break;
			--length;
			if (name[length] == '/') goto extension_done;
		}
		if (length) name[length] = 0;
	}
extension_done:
	strcat(name, ".lin");
	f = fopen(name, "r");
	if (!f) return;
	Sys_Printf("Reading pointfile %s\n", name);



	assert(s_num_points == 0);
	while (fscanf(f, "%f %f %f\n", &v[0], &v[1], &v[2]) == 3) {
		if (s_num_points < 8192) {
			VectorCopy(v, s_pointvecs[s_num_points]);
			s_num_points++;
		}
	}
	s_check_point = 0;
	fclose(f);
}





extern const float colorRed[4];

void Pointfile_Draw(void)
{
	unsigned int packed;
	GfxPointVertex verts[1362];
	int vertCount;
	int i;

	re.ColorToBytes( colorRed, &packed );
	i = 1;
	vertCount = 0;

	if ( i < s_num_points )
	{
		do
		{
			vertCount = R_Add3DLine( verts, s_pointvecs[i - 1], s_pointvecs[i],
				&packed, 4, vertCount, 1362 );
			++i;
		}
		while ( i < s_num_points );

		if ( vertCount )
			re.AddLines( vertCount / 2, 4, verts );
	}
}





















void Pointfile_Clear(void) { s_num_points = 0; }
int Pointfile_HasPoints(void) { return s_num_points != 0; }
