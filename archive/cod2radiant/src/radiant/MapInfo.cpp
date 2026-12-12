#include "stdafx.h"
#include <afxtempl.h>
#include <stdlib.h>
#include "../src/universal/assertive.h"

#define mapinfo_assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }











static void CountBrush(brush_t *b, int *stats)
{
#line 30
	assert(b);
#line 31
	assert(stats);
	if (b->patch)
	{
		if (b->patch->def->type & 0x40)
			stats[2]++;
		else
			stats[1]++;
	}
	else
		stats[0]++;
}

void CountMapObjects(int *worldStats, int *prefabStats, brush_t *brushList, entityInst_t *entList)
{
#line 54
	assert(worldStats);
#line 55
	assert(prefabStats);
#line 56
	assert(brushList);
	for (brush_t *b = brushList->next; b != brushList; b = b->next)
	{
#line 60
		mapinfo_assert1(b->owner);
#line 61
		assert(b->owner->def == b->def->owner);
		if (b->owner->def->eclass->fixedsize == 0)
			CountBrush(b, worldStats);
	}
	for (entityInst_t *e = entList->next; e != entList; e = e->next)
	{
		eclass_t *ec = e->def->eclass;
		if (ec->fixedsize)
		{
			if (ec->nShowFlags & 0x10)
			{
				worldStats[6]++;
				if (e->prefab)
					CountMapObjects(prefabStats, prefabStats, &e->prefab->brushes, (entityInst_t *)e->prefab);
			}
			else if ((ec->nShowFlags & 8) || Eclass_hasModel(ec))
				worldStats[5]++;
			else
				worldStats[4]++;
		}
		else
			worldStats[3]++;
	}
}

void CountEntityClasses(CMapStringToPtr *map, entityInst_t *entList)
{
#line 99
	assert(entList);
	int nValue = 0;
	for (entityInst_t *e = entList->next; e != entList; e = e->next)
	{
		nValue = 0;
		map->Lookup(e->def->eclass->name, reinterpret_cast<void *&>(nValue));
		nValue++;
		map->SetAt(e->def->eclass->name, reinterpret_cast<void *>(nValue));
		if ((e->def->eclass->nShowFlags & 0x10) && e->prefab)
			CountEntityClasses(map, (entityInst_t *)e->prefab);
	}
}

#include "MapInfo.h"

CMapInfo::CMapInfo(CWnd *pParent)
	: CDialog(CMapInfo::IDD, pParent)
{
}
void CMapInfo::DoDataExchange(CDataExchange *pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, 0x3f5, m_lstEntity);
}

BEGIN_MESSAGE_MAP(CMapInfo, CDialog)
END_MESSAGE_MAP()

void CMapInfo::MapInfo_03_Item(int id, int value)
{
	char text[32];
	assert( text ); // retail has an assert here that the compiler dropped; its text is unknown
	CWnd *item = GetDlgItem(id);
#line 149
	assert(item);
	itoa(value, text, 10);
	item->SetWindowText(text);
}



BOOL CMapInfo::OnInitDialog()
{
	CDialog::OnInitDialog();
	int w[7];
	int p[7];
	memset(w, 0, sizeof(w));
	memset(p, 0, sizeof(p));
	Select_Deselect(1);
	CountMapObjects(w, p, &active_brushes, (entityInst_t *)&entityInsts);
	int wBrushes = w[0] + w[1] + w[2];
	int pBrushes = p[0] + p[1] + p[2];
	int wEnts = w[3] + w[4] + w[5] + w[6];
	int pEnts = p[3] + p[4] + p[5] + p[6];
	MapInfo_03_Item(0x5d2, w[0]);
	MapInfo_03_Item(0x5d5, w[1]);
	MapInfo_03_Item(0x5d8, w[2]);
	MapInfo_03_Item(0x5db, wBrushes);
	MapInfo_03_Item(0x5de, w[3]);
	MapInfo_03_Item(0x5e1, w[4]);
	MapInfo_03_Item(0x5e4, w[5]);
	MapInfo_03_Item(0x5e7, w[6]);
	MapInfo_03_Item(0x5ea, wEnts);
	MapInfo_03_Item(0x5d3, p[0]);
	MapInfo_03_Item(0x5d6, p[1]);
	MapInfo_03_Item(0x5d9, p[2]);
	MapInfo_03_Item(0x5dc, pBrushes);
	MapInfo_03_Item(0x5df, p[3]);
	MapInfo_03_Item(0x5e2, p[4]);
	MapInfo_03_Item(0x5e5, p[5]);
	MapInfo_03_Item(0x5e8, p[6]);
	MapInfo_03_Item(0x5eb, pEnts);
	MapInfo_03_Item(0x5d4, p[0] + w[0]);
	MapInfo_03_Item(0x5d7, p[1] + w[1]);
	MapInfo_03_Item(0x5da, p[2] + w[2]);
	MapInfo_03_Item(0x5dd, w[0] + w[1] + w[2] + p[0] + p[1] + p[2]);
	MapInfo_03_Item(0x5e0, p[3] + w[3]);
	MapInfo_03_Item(0x5e3, p[4] + w[4]);
	MapInfo_03_Item(0x5e6, p[5] + w[5]);
	MapInfo_03_Item(0x5e9, p[6] + w[6]);
	MapInfo_03_Item(0x5ec, pEnts + wEnts);

	CMapStringToPtr mapEntity(10);
	CountEntityClasses(&mapEntity, (entityInst_t *)&entityInsts);
	m_lstEntity.ResetContent();
	m_lstEntity.SetTabStops(196);
	CString strKey;
	POSITION pos = mapEntity.GetStartPosition();
	while (pos)
	{
		void *value;
		mapEntity.GetNextAssoc(pos, strKey, value);
		CString strList;
		strList.Format("%s\t%i", (const char *)strKey, (int)value);
		m_lstEntity.AddString(strList);
	}
	UpdateData(FALSE);
	return TRUE;
}
