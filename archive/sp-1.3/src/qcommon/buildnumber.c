// build identification; original file name unknown
#include <stdio.h>

#define BUILD_NUMBER "pc_1.3_1_1"
#define BUILD_TIME   "Thu Mar 30 2006 07:35:42PM"

char buildInfo[128];

const char *getBuildNumber( void )
{
	sprintf(buildInfo, "%s %s", BUILD_NUMBER, BUILD_TIME);
	return buildInfo;
}
