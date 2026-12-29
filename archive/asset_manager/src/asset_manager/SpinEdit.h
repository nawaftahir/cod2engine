#ifndef SPINEDIT_H
#define SPINEDIT_H

#include "Component.h"

#define MAX_SPINEDIT            1000
#define IDC_SPINEDIT_START      3000
#define IDC_SPINEDIT_END        3999

class SpinEdit : public LabelComponent
{
public:
    SpinEdit( int smallStep, int bigStep );
    virtual ~SpinEdit();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Changed( void );
    static void Changed( int i );
    static void Init( void );

    static SpinEdit *list[MAX_SPINEDIT];
    static bool updating;

    CStatic         *m_pStatic;
    CEdit           *m_pEdit;
    CSpinButtonCtrl *m_pButtons;
    int              m_iIndex;
    int              m_smallStep;
    int              m_bigStep;
};

#endif
