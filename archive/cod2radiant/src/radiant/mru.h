#pragma once

// most-recently-used file list (Q3Radiant MRU.H)
#define NBMRUMENUSHOW   6
#define NBMRUMENU       9
#define IDMRU           8000
#define MAXSIZEMRUITEM  128

typedef struct
{
    WORD wNbItemFill;
    WORD wNbLruShow;
    WORD wNbLruMenu;
    WORD wMaxSizeLruItem;
    WORD wIdMru;
    LPSTR lpMRU;
} MRUMENU;

typedef MRUMENU * LPMRUMENU;

LPMRUMENU CreateMruMenu(WORD wNbLruShowInit, WORD wNbLruMenuInit, WORD wMaxSizeLruItemInit, WORD wIdMruInit);
LPMRUMENU CreateMruMenuDefault(void);
void DeleteMruMenu(LPMRUMENU lpMruMenu);
void SetNbLruShow(LPMRUMENU lpMruMenu, WORD wNbLruShowInit);
BOOL SetMenuItem(LPMRUMENU lpMruMenu, WORD wItem, LPSTR lpItem);
BOOL GetMenuItem(LPMRUMENU lpMruMenu, WORD wItem, BOOL fIDMBased, LPSTR lpItem, UINT uiSize);
void AddNewItem(LPMRUMENU lpMruMenu, LPSTR lpItem);
BOOL DelMenuItem(LPMRUMENU lpMruMenu, WORD wItem, BOOL fIDMBased);
void PlaceMenuMRUItem(LPMRUMENU lpMruMenu, HMENU hMenu, UINT uiItem);
BOOL SaveMruInIni(LPMRUMENU lpMruMenu, LPSTR lpszSection, LPSTR lpszFile);
BOOL LoadMruInIni(LPMRUMENU lpMruMenu, LPSTR lpszSection, LPSTR lpszFile);
BOOL IsWin395OrHigher(void);
BOOL SaveMruInReg(LPMRUMENU lpMruMenu, LPSTR lpszKey);
BOOL LoadMruInReg(LPMRUMENU lpMruMenu, LPSTR lpszKey);
