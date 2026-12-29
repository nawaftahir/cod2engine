#ifndef SCROLLBOX_H
#define SCROLLBOX_H

#include "Component.h"

#define MAX_SCROLLBOX           1000
#define IDC_SCROLLBOX_START     1000
#define IDC_SCROLLBOX_END       1999

/* Passes the mouse wheel on to its parent window. Original name unknown. */
class CScrollComboBox : public CComboBox
{
protected:
    virtual LRESULT WindowProc( UINT message, WPARAM wParam, LPARAM lParam );
};


class ScrollBox : public LabelComponent
{
public:
    ScrollBox();
    virtual void  ProcessEvent( Command *command );
    virtual ~ScrollBox();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        SelChanged( void );
    static void SelChanged( int i );
    static void Init( void );

    static ScrollBox *list[MAX_SCROLLBOX];

    CStatic         *m_pStatic;
    CScrollComboBox *m_pComboBox;
    bool             m_sorted;
    int              m_iIndex;
};

#endif
