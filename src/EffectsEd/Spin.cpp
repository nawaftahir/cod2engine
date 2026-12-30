#include "stdafx.h"
#include "Spin.h"
#include "NumEdit.h"
#include "../src/universal/assertive.h"
#include <math.h>

IMPLEMENT_DYNAMIC(Spin, CSpinButtonCtrl)

BEGIN_MESSAGE_MAP(Spin, CSpinButtonCtrl)
	ON_NOTIFY_REFLECT(UDN_DELTAPOS, OnDeltaPos)
END_MESSAGE_MAP()

Spin::Spin()
{
	m_scale = 1.0f;
}

void Spin::StepValue(int delta) // original name unknown
{
	NumEdit *edit = (NumEdit *)GetBuddy();
	float step;
	float value;

#line 26
	assert(edit);
	step = delta * m_scale;
	value = edit->GetNumber();
	if (value == -step)
		value = 0.0f;
	else
		value += step;
	value = (float)floor(value / step + 0.5) * step;
	edit->SetNumber(value);
}

void Spin::OnDeltaPos(NMHDR *pNMHDR, LRESULT *pResult) // original name unknown
{
	NM_UPDOWN *pNMUpDown = (NM_UPDOWN *)pNMHDR;

	if (pNMUpDown->iPos <= pNMUpDown->iDelta || pNMUpDown->iPos >= 1000 - pNMUpDown->iDelta)
		pNMUpDown->iPos = 500;
	StepValue(pNMUpDown->iDelta);
	*pResult = 0;
}

void Spin::SetScale(float scale) // original name unknown
{
	m_scale = scale;
}
