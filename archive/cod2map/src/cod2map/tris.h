#pragma once

/* tris.h: auxiliary vertex data helpers shared by the triangle code */

extern "C" bool AuxDataOverlaps(int auxElemSize, const char *from, int fromIndex, char *to, int toIndex, int copyCount);

inline char *AuxDataElem(int auxElemSize, char *auxData, int index)
{
  return auxData + auxElemSize * index;
}

inline const char *AuxDataElem(int auxElemSize, const char *auxData, int index)
{
  return auxData + auxElemSize * index;
}

inline void AuxDataCopy(int auxElemSize, const char *from, int fromIndex, int copyCount, char *to, int toIndex)
{
#line 125
  Assert( !AuxDataOverlaps( auxElemSize, from, fromIndex, to, toIndex, copyCount ) );
  memcpy(AuxDataElem(auxElemSize, to, toIndex), AuxDataElem(auxElemSize, from, fromIndex), auxElemSize * copyCount);
}

/* closes the gap of shiftAmount elements at destIdx */
inline void AuxDataMove(int auxElemSize, char *auxData, int destIdx, int shiftAmount, int arrayLen)
{
  memmove(AuxDataElem(auxElemSize, auxData, destIdx), AuxDataElem(auxElemSize, auxData, destIdx + shiftAmount), auxElemSize * (arrayLen - destIdx));
}
