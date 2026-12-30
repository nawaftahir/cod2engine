#pragma once
#include "../src/universal/q_shared.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/dvar.h"
#include "../common/radassert.h"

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
