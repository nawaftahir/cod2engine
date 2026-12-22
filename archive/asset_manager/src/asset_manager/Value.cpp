/* Original: e:\trees\asset_manager\asset_manager\Value.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x00427b40 */
Value::Value( Variable *variable )
{
#line 7
    assert( variable );

    m_parent = variable;
}


/* 0x00427be0 */
Value::~Value()
{
}


/* 0x00427bf0, original name unknown */
void Value::HandleEvent( Command *command, Variable *variable )
{
}


/* 0x00427c00, original name unknown */
std::string Value::toString( void )
{
    return "";
}


/* 0x00427c30 */
void Value::Finalize( Variable *variable )
{
}


/* 0x00427c40 */
void Value::SetModified( void )
{
#line 31
    assert( m_parent );

    m_parent->SetModified();
}


/* 0x00427c90, original name unknown */
void Value::SetScopeModified( void )
{
#line 38
    assert( m_parent );

    m_parent->SetScopeModified();
}
