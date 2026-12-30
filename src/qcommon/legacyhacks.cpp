#ifdef COD2SP
#include "../universal/q_shared.h"
#endif
#include "legacyhacks.h"

#ifndef COD2SP
// original names unknown
void UnusedStubA(void)
{
}

void UnusedStubB(void)
{
}
#endif

LegacyHacks legacyHacksArray[1];
LegacyHacks *legacyHacks = legacyHacksArray;
int marker_legacyhacks;
