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

    static FloatEdit *list[MAX_FLOATEDIT];
    static bool updating;

    CStatic         *m_pStatic;
    CEdit           *m_pEdit;
    CSpinButtonCtrl *m_pButtons;
    int              m_iIndex;
    int              m_noLeadingDigit;      /* the text starts with the dot */
    int              m_leadingZeros;
    int              m_trailingZeros;
    float            m_smallStep;
    float            m_bigStep;
};

#endif
