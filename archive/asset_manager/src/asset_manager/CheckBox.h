/* Original: e:\trees\asset_manager\asset_manager\CheckBox.h (name from .\CheckBox.cpp) */

#ifndef CHECKBOX_H
#define CHECKBOX_H

#include "Component.h"

#define MAX_CHECKBOX        1000
#define IDC_CHECKBOX_START  15000
#define IDC_CHECKBOX_END    15999

class CheckBox : public LabelComponent
{
public:
    CheckBox();
    virtual void  HandleEvent( Command *command );
    virtual ~CheckBox();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Clicked( void );
    static void Clicked( int i );
    static void Init( void );

    static CheckBox *list[MAX_CHECKBOX];    /* 0x00448000 */

    CButton *m_pButton;                     /* +0x8c */
    bool     m_rightText;                   /* +0x90 */
    int      m_iIndex;                      /* +0x94 */
};

#endif
