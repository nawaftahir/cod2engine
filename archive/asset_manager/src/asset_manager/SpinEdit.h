/* Original: e:\trees\asset_manager\asset_manager\SpinEdit.h (name from .\SpinEdit.cpp) */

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

    static SpinEdit *list[MAX_SPINEDIT];    /* 0x00464538 */
    static bool updating;                   /* 0x004654d8 */

    CStatic         *m_pStatic;             /* +0x8c */
    CEdit           *m_pEdit;               /* +0x90 */
    CSpinButtonCtrl *m_pButtons;            /* +0x94 */
    int              m_iIndex;              /* +0x98 */
    int              m_smallStep;           /* +0x9c */
    int              m_bigStep;             /* +0xa0 */
};

#endif
