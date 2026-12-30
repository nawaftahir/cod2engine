#ifndef EDIT_H
#define EDIT_H

#include "Component.h"

#define MAX_EDIT            1000
#define IDC_EDIT_START      2000
#define IDC_EDIT_END        2999

class Edit : public LabelComponent
{
public:
    Edit( int multiLine );
    virtual void  ProcessEvent( Command *command );
    virtual ~Edit();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Changed( void );
    static void Changed( int i );
    static void GetText( const char *staticText, char *editText, int size );
    static void Init( void );

    static Edit *list[MAX_EDIT];
    static bool updating;

    CStatic *m_pStatic;
    CEdit   *m_pEdit;
    int      m_iIndex;
    int      m_multiLine;
};

#endif
