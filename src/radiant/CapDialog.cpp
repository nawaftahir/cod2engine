#include "stdafx.h"
#include "CapDialog.h"


CCapDialog::CCapDialog(CWnd* pParent /*=NULL*/)
	: CDialog(CCapDialog::IDD, pParent)
{
	m_nCap = 0;
}
void CCapDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Radio(pDX, 1285, m_nCap);
}

BEGIN_MESSAGE_MAP(CCapDialog, CDialog)
END_MESSAGE_MAP()

int StringLength(const char *text)
{
    return (int)strlen(text);
}
