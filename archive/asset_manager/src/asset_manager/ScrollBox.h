/* Original: e:\trees\asset_manager\asset_manager\ScrollBox.h (name from .\ScrollBox.cpp) */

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
    virtual void  HandleEvent( Command *command );
    virtual ~ScrollBox();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        SelChanged( void );
    static void SelChanged( int i );
    static void Init( void );

    static ScrollBox *list[MAX_SCROLLBOX];  /* 0x00462590 */

    CStatic         *m_pStatic;             /* +0x8c */
    CScrollComboBox *m_pComboBox;           /* +0x90 */
    bool             m_sorted;              /* +0x94 */
    int              m_iIndex;              /* +0x98 */
};

#endif
