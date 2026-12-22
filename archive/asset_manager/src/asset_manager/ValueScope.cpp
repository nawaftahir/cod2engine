/* Original: e:\trees\asset_manager\asset_manager\ValueScope.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x0042b300 */
ValueScope::ValueScope( Variable *variable, VariableScope *scope ) : Value( variable )
{
    m_scope = scope;
}


/* 0x0042b320 */
std::string ValueScope::toScript( int indent )
{
#line 13
    assertmsg( false, "ValueScope::toScript was called" );

    return "";
}


/* 0x0042b380 */
bool ValueScope::fromScript( char **text )
{
#line 19
    assertmsg( false, "ValueScope::fromScript was called" );

    return false;
}


/* 0x0042b3c0 */
void ValueScope::fromString( std::string value )
{
#line 25
    assertmsg( false, "ValueScope::fromString was called" );
}
