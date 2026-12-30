#pragma once
#include "../src/universal/q_shared.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/dvar.h"
#include "../cod2rad/radassert.h"

typedef struct AabbTreeNode_s {
	int firstItem;
	int itemCount;
	int firstChild;
	int childCount;
} AabbTreeNode_t;

typedef struct AabbTreeBuilder_s {
	void *itemData;
	int itemCount;
	int itemStride;
	int hasBoundsData;
	float *itemMins;
	float *itemMaxs;
	AabbTreeNode_t *nodes;
	int maxNodes;
	int minPartitionSize;
	int minLeafItems;
} AabbTreeBuilder_t;


#define MIDF(a, b) (((a) + (b)) * 0.5f)
#define BoundsVolume(mins, maxs) (((maxs)[0] - (mins)[0]) * ((maxs)[1] - (mins)[1]) * ((maxs)[2] - (mins)[2]))

// retail shape: one ignore byte per assert; fatal flag 0 / 1
#define ABT_ASSERT(cond, flag, fatal) \
	do { \
		if ( !(cond) ) { if ( (flag) ) {} else  \
		{ \
			switch ( MyAssertHandler( #cond, __FILE__, __LINE__, fatal, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				(flag) = 1; \
				break; \
			} \
		} } else {} \
	} while (0)
#define Assert(cond, flag) ABT_ASSERT(cond, flag, 0)
#define AssertFatal(cond, flag) ABT_ASSERT(cond, flag, 1)
