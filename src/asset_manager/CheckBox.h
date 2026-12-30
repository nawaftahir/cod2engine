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
    virtual void  ProcessEvent( Command *command );
    virtual ~CheckBox();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Clicked( void );
    static void Clicked( int i );
    static void Init( void );

    static CheckBox *list[MAX_CHECKBOX];

    CButton *m_pButton;
    bool     m_rightText;
    int      m_iIndex;
};

#endif
