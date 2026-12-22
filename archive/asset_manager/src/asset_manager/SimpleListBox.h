/* Original: e:\trees\asset_manager\asset_manager\SimpleListBox.h (name from .\SimpleListBox.cpp) */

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

    static SimpleListBox *list[MAX_SIMPLELISTBOX];  /* 0x00463558 */
    static bool updating;                           /* 0x004644f8 */

    CStatic  *m_pStatic;                    /* +0x8c */
    CButton  *m_pButton;                    /* +0x90 */
    CListBox *m_pListBox;                   /* +0x94 */
    CEdit    *m_pEdit;                      /* +0x98 */
    int       m_iIndex;                     /* +0x9c */
    bool      m_expanded;                   /* +0xa0 */
};

#endif
