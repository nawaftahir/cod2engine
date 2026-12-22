/* Original: e:\trees\asset_manager\asset_manager\FloatEdit.h (name from .\FloatEdit.cpp) */

#ifndef FLOATEDIT_H
#define FLOATEDIT_H

#include "Component.h"

#define MAX_FLOATEDIT               1000
#define IDC_FLOATEDIT_START         4000
#define IDC_FLOATEDIT_END           4999
#define IDC_FLOATEDITCLICKED_START   5000
#define IDC_FLOATEDITCLICKED_END     5999

class FloatEdit : public LabelComponent
{
public:
    FloatEdit( float smallStep, float bigStep );
    virtual ~FloatEdit();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Changed( void );
    void        Spin( void );
    static void Changed( int i );
    static void Spin( int i );
    static void Init( void );

    static FloatEdit *list[MAX_FLOATEDIT];  /* 0x0044bf68 */
    static bool updating;                   /* 0x0044cf08 */

    CStatic         *m_pStatic;             /* +0x8c */
    CEdit           *m_pEdit;               /* +0x90 */
    CSpinButtonCtrl *m_pButtons;            /* +0x94 */
    int              m_iIndex;              /* +0x98 */
    int              m_noLeadingDigit;      /* +0x9c, the text starts with the dot */
    int              m_leadingZeros;        /* +0xa0 */
    int              m_trailingZeros;       /* +0xa4 */
    float            m_smallStep;           /* +0xa8 */
    float            m_bigStep;             /* +0xac */
};

#endif
