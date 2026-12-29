#include "ValueScope.h"
#include "assertive.h"


ValueScope::ValueScope( Variable *variable, VariableList *scope ) : Value( variable )
{
    m_scope = scope;
}


std::string ValueScope::toScript( int indent )
{
#line 13
    assertmsg( false, "ValueScope::toScript was called" );

    return "";
}


bool ValueScope::fromScript( char **text )
{
#line 19
    assertmsg( false, "ValueScope::fromScript was called" );

    return false;
}


void ValueScope::fromString( std::string value )
{
#line 25
    assertmsg( false, "ValueScope::fromString was called" );
}
