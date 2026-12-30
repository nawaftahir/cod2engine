#include "../universal/q_shared.h"
#include "legacyhacks.h"

#ifndef COD2SP
// The two functions are not in the Mac build; their names are unknown.
void UnusedStubA(void)
{
}

void UnusedStubB(void)
{
}
#endif // COD2SP

LegacyHacks legacyHacksArray[1];
LegacyHacks *legacyHacks = legacyHacksArray;
int marker_legacyhacks;
