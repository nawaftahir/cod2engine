#pragma once

extern "C" bool AuxDataOverlaps(int auxElemSize, const char *from, int fromIndex, char *to, int toIndex, int copyCount);

inline char *AuxDataElem(int auxElemSize, char *auxData, int index) // original name unknown
{
  return auxData + auxElemSize * index;
}

inline const char *AuxDataElem(int auxElemSize, const char *auxData, int index) // original name unknown
{
  return auxData + auxElemSize * index;
}

inline void AuxDataCopy(int auxElemSize, const char *from, int fromIndex, int copyCount, char *to, int toIndex) // original name unknown
{
#line 125
  Assert( !AuxDataOverlaps( auxElemSize, from, fromIndex, to, toIndex, copyCount ) );
  memcpy(AuxDataElem(auxElemSize, to, toIndex), AuxDataElem(auxElemSize, from, fromIndex), auxElemSize * copyCount);
}

inline void AuxDataMove(int auxElemSize, char *auxData, int destIdx, int shiftAmount, int arrayLen) // original name unknown
{
  memmove(AuxDataElem(auxElemSize, auxData, destIdx), AuxDataElem(auxElemSize, auxData, destIdx + shiftAmount), auxElemSize * (arrayLen - destIdx));
}
