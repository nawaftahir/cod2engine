/* Original: e:\trees\asset_manager\asset_manager\Edit.h (name from .\Edit.cpp) */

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
    virtual void  HandleEvent( Command *command );
    virtual ~Edit();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Changed( void );
    static void Changed( int i );
    static void GetText( const char *staticText, char *editText, int size );
    static void Init( void );

    static Edit *list[MAX_EDIT];            /* 0x00449fc8 */
    static bool updating;                   /* 0x0044af68 */

    CStatic *m_pStatic;                     /* +0x8c */
    CEdit   *m_pEdit;                       /* +0x90 */
    int      m_iIndex;                      /* +0x94 */
    int      m_multiLine;                   /* +0x98 */
};

#endif
