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
    virtual void  ProcessEvent( Command *command );
    virtual void  ValueUpdated( Variable *value );
    virtual void  ValueDestroyed( Variable *value );
    virtual bool  IsVisible( void );
    virtual ~ListBox();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        SetVariables( Variable *mapVal, Variable *selVal );
    void        Fill( void );
    void        SelChanged( void );
    static void SelChanged( int i );
    static void Init( void );

    static ListBox *list[MAX_LISTBOX];

    CListBox    *m_pListBox;
    Variable    *m_mapVal;
    Variable    *m_selVal;
    bool         m_filling;
    std::string  m_typeName;
    int          m_iIndex;
    Variable    *m_iterExpr;
    Variable    *m_iterVar;
    bool         m_unsorted;
};

#endif
