#include "Value.h"
#include "Variable.h"
#include "assertive.h"


Value::Value( Variable *variable )
{
#line 7
    assert( variable );

    m_parent = variable;
}


Value::~Value()
{
}


void Value::ProcessEvent( Command *command, Variable *variable )
{
}


std::string Value::CastString( void )
{
    return "";
}


void Value::InitValues( Variable *variable )
{
}


void Value::Updated( void )
{
#line 31
    assert( m_parent );

    m_parent->Updated();
}
#ifndef CONVERTER


// original name unknown
void Value::SetScopeModified( void )
{
#line 38
    assert( m_parent );

    m_parent->SetScopeModified();
}
#endif
