/* Original: e:\trees\asset_manager\asset_manager\ListBox.h (name from .\ListBox.cpp) */

#ifndef LISTBOX_H
#define LISTBOX_H

#include "Component.h"

#define MAX_LISTBOX         1000
#define IDC_LISTBOX_START   10000
#define IDC_LISTBOX_END     10999

/* Lists the entries of a map variable and keeps the picked one in a string variable. */
class ListBox : public Component
{
public:
    ListBox();
    virtual void  HandleEvent( Command *command );
    virtual void  OnChange( Variable *value );
    virtual void  OnDestroy( Variable *value );
    virtual bool  IsVisible( void );
    virtual ~ListBox();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        SetVariables( Variable *mapVal, Variable *selVal );
    void        Fill( void );
    void        SelChanged( void );
    static void SelChanged( int i );
    static void Init( void );

    static ListBox *list[MAX_LISTBOX];      /* 0x0044cf48 */

    CListBox    *m_pListBox;                /* +0x48 */
    Variable    *m_mapVal;                  /* +0x4c */
    Variable    *m_selVal;                  /* +0x50 */
    bool         m_filling;                 /* +0x54 */
    std::string  m_typeName;                /* +0x58 */
    int          m_iIndex;                  /* +0x74 */
    Variable    *m_iterExpr;                /* +0x78 */
    Variable    *m_iterVar;                 /* +0x7c */
    bool         m_unsorted;                /* +0x80 */
};

#endif
