#ifndef SIMPLELISTBOX_H
#define SIMPLELISTBOX_H

#include "Component.h"

#define MAX_SIMPLELISTBOX               1000
#define IDC_SIMPLELISTBOX_START         11000
#define IDC_SIMPLELISTBOX_END           11999
#define IDC_SIMPLELISTBOX_BUTTON_START  12000
#define IDC_SIMPLELISTBOX_BUTTON_END    12999
#define IDC_SIMPLELISTBOX_EDIT_START    13000
#define IDC_SIMPLELISTBOX_EDIT_END      13999

/* An enum shown as an edit field, the button opens the full list. */
class SimpleListBox : public LabelComponent
{
public:
    SimpleListBox();
    virtual bool  IsVisible( void );
    virtual ~SimpleListBox();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        SelChanged( void );
    void        Clicked( void );
    void        Changed( void );
    static void SelChanged( int i );
    static void Clicked( int i );
    static void Changed( int i );
    static void Init( void );

    static SimpleListBox *list[MAX_SIMPLELISTBOX];
    static bool updating;

    CStatic  *m_pStatic;
    CButton  *m_pButton;
    CListBox *m_pListBox;
    CEdit    *m_pEdit;
    int       m_iIndex;
    bool      m_expanded;
};

#endif
