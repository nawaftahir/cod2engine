#include <vector>

#include "Variable.h"
#include "Type.h"
#include "Value.h"
#include "parser.h"
#include "utils.h"
#include "q_import.h"
#include "assertive.h"


#ifndef CONVERTER
std::string  g_missingName;     // original name unknown
Variable    *archiveData;
#else
Variable *archiveData;
#endif


static bool SkipBlock( char **text );


Variable::Variable()
{
    m_listeners = 0;
    m_scope     = 0;
    m_value     = 0;
    m_type      = 0;
    m_next      = this;
    m_prev      = this;
    m_initExpr  = 0;
    m_archive   = false;
#ifndef CONVERTER
    m_modified  = false;
#endif
}


Variable::~Variable()
{
    while ( m_listeners )
    {
        m_listeners->m_listener->ValueDestroyed( this );
    }

#ifndef CONVERTER
    SetScopeModified();

#endif
    if ( m_value )
    {
        delete m_value;
        m_value = 0;
    }

#line 39
    assert( m_prev == this );
    assert( m_next == this );
}


void ValueListener::ValueDestroyed( Variable *variable )
{
    variable->RemoveListener( this );
}


void Variable::DestroyValue( void )
{
    if ( m_value )
    {
        delete m_value;
        m_value = 0;
    }
}


void Variable::AddBefore( Variable *next )
{
    m_prev               = next->m_prev;
    m_next               = next;
    next->m_prev->m_next = this;
    next->m_prev         = this;
}


void Variable::Remove( void )
{
    m_prev->m_next = m_next;
    m_next->m_prev = m_prev;
    m_prev         = this;
    m_next         = this;
}


std::string Variable::GetName( void )
{
    return m_name;
}


void Variable::AddListener( ValueListener *listener )
{
    ValueListenerNode *newListener;

    newListener = new ValueListenerNode();

    newListener->m_listener = listener;

    if ( !m_listeners )
    {
        newListener->m_next = newListener;
        newListener->m_prev = newListener;
        m_listeners         = newListener;
        return;
    }

    newListener->m_next         = m_listeners;
    newListener->m_prev         = m_listeners->m_prev;
    m_listeners->m_prev->m_next = newListener;
    m_listeners->m_prev         = newListener;
}


void Variable::RemoveListener( ValueListener *listener )
{
    ValueListenerNode *oldListener;

    if ( !m_listeners )
    {
        return;
    }

    oldListener = m_listeners;

    do
    {
        if ( oldListener->m_listener == listener )
        {
            break;
        }

        oldListener = oldListener->m_next;
    }
    while ( oldListener != m_listeners );

    if ( m_listeners == oldListener )
    {
        if ( m_listeners == oldListener->m_next )
        {
#line 114
            assert( oldListener == oldListener->m_prev );
            m_listeners = 0;
        }
        else
        {
            m_listeners = oldListener->m_next;
        }
    }

    oldListener->m_prev->m_next = oldListener->m_next;
    oldListener->m_next->m_prev = oldListener->m_prev;

    delete oldListener;
}


#ifndef CONVERTER
// original name unknown
void Variable::SetScopeModified( void )
{
    m_modified = true;

    if ( m_scope )
    {
        m_scope->SetScopeModified();
    }
}


#endif
void Variable::Updated( void )
{
    std::vector< ValueListener * >            listeners;
    std::vector< ValueListener * >::iterator  it;
    ValueListenerNode                        *node;

#ifndef CONVERTER
    SetScopeModified();

#endif
    if ( m_listeners )
    {
        node = m_listeners;

        do
        {
            listeners.push_back( node->m_listener );
            node = node->m_next;
        }
        while ( node != m_listeners );

        for ( it = listeners.begin(); it != listeners.end(); it++ )
        {
            ( *it )->ValueUpdated( this );
        }
    }
}


void Variable::CreateDefaultValue( void )
{
#line 164
    assert( !m_value );

    m_value = m_type->CreateDefaultValue( this );
}


void Variable::fromString( std::string value )
{
    m_value->fromString( value );
}


std::string Variable::toScript( int indent )
{
    if ( !HasValue() )
    {
        return "";
    }

    return MakeTabs( indent ) + std::string( "\"" ) + ConvertToFileFormat( m_name ) + "\" " + m_value->toScript( indent );
}


bool Variable::fromScript( char **text )
{
    return m_value->fromScript( text );
}


bool Variable::HasValue( void ) // original name unknown
{
    return m_value && m_type->m_hasValue;
}


void Variable::ProcessEvent( Command *command )
{
#line 197
    assert( m_value );

    if ( command->name == "archive" )
    {
        archiveData = this;
        m_archive   = true;
        return;
    }

    m_value->ProcessEvent( command, this );
}


void Variable::ValueUpdated( Variable *variable )
{
    Updated();
}


void TempVariable::RemoveListener( ValueListener *listener )
{
    Variable::RemoveListener( listener );

    if ( !m_listeners )
    {
        delete this;
    }
}


void TempVariable::ValueDestroyed( Variable *variable )
{
    delete this;
}


VariableList::VariableList()
{
    m_owner = 0;
}


VariableList::~VariableList()
{
    Clear();
}


Variable *VariableList::CreateVariable( std::string name, Type *type )
{
    Variable *variable;

    if ( GetVariable( name ) )
    {
        throw va( "duplicate variable name '%s'", name.c_str() );
    }

    variable = type->CreateVariable();

    set[name] = variable;

    variable->m_name  = name;
    variable->m_scope = this;

    variable->AddBefore( &m_head );

    variable->m_type = type;

    return variable;
}


void VariableList::RemoveVariable( std::string unsignedValue )
{
    std::map< std::string, Variable * >::iterator  iter;
    Variable                                      *variable;

    iter = set.find( unsignedValue );
#line 257
    assert( iter != set.end() );

    variable = iter->second;
    assert( variable );

    variable->Remove();

    set.erase( unsignedValue );

    delete variable;
}


void VariableList::RenameVariable( std::string oldName, std::string newName )
{
    std::map< std::string, Variable * >::iterator  iter;
    Variable                                      *variable;

#line 271
    assert( !GetVariable(newName) );

    iter = set.find( oldName );
    assert( iter != set.end() );

    variable = iter->second;
    assert( variable );

    set.erase( oldName );
    set[newName] = variable;

    variable->m_name = newName;
}


void VariableList::DuplicateVariable( std::string srcName, std::string dstName )
{
    std::map< std::string, Variable * >::iterator  iter;
    Variable                                      *variable;
    std::string                                    script;
    char                                          *text;

    iter = set.find( srcName );
#line 291
    assert( iter != set.end() );

    variable = iter->second;
    assert( variable );

    script = variable->m_value->toScript( 0 );

    iter = set.find( dstName );
    assert( iter != set.end() );

    variable = iter->second;
    assert( variable );

    text = (char *)script.c_str();
    variable->fromScript( &text );
}


Variable *VariableList::GetNextVariable( std::string name )
{
    std::map< std::string, Variable * >::iterator iter;

    iter = set.find( name );
#line 313
    assert( iter != set.end() );

    iter++;

    if ( iter != set.end() )
    {
        return iter->second;
    }

    iter = set.find( name );
#line 320
    assert( iter != set.end() );

    if ( iter == set.begin() )
    {
        return 0;
    }

    iter--;

    return iter->second;
}


Variable *VariableList::GetVariable( std::string unsignedValue )
{
    std::map< std::string, Variable * >::iterator iter;

    iter = set.find( unsignedValue );

    if ( iter != set.end() )
    {
        return iter->second;
    }

#ifndef CONVERTER
    g_missingName = unsignedValue;

#endif
    return 0;
}


std::string VariableList::toScript( int indent )
{
    std::string  text;
    Variable    *variable;

    for ( variable = m_head.m_next; variable != &m_head; variable = variable->m_next )
    {
#line 353
        assert( variable->m_name != "}" );

        text += variable->toScript( indent );
    }

    return text;
}


static bool SkipParameters( char **text )
{
    std::string token;

    for ( ;; )
    {
        token = COM_Parse( text );

        if ( token == "" )
        {
            if ( !*text )
            {
                return false;
            }

            continue;
        }

        switch ( token[0] )
        {
        case '{':
            if ( !SkipBlock( text ) )
            {
                return false;
            }
            break;

        case '(':
            if ( !SkipParameters( text ) )
            {
                return false;
            }
            break;

        case '}':
            return false;

        case ')':
            return true;
        }
    }
}


static bool SkipBlock( char **text )
{
    std::string token;

    for ( ;; )
    {
        token = COM_Parse( text );

        if ( token == "" )
        {
            if ( !*text )
            {
                return false;
            }

            continue;
        }

        switch ( token[0] )
        {
        case '{':
            if ( !SkipBlock( text ) )
            {
                return false;
            }
            break;

        case '}':
            return true;

        case '(':
            if ( !SkipParameters( text ) )
            {
                return false;
            }
            break;

        case ')':
            return false;
        }
    }
}


bool SkipValue( char **text )
{
    std::string token;

    token = COM_Parse( text );

    if ( token == "" )
    {
        if ( !*text )
        {
            return false;
        }

        return true;
    }

    switch ( token[0] )
    {
    case '{':
        return SkipBlock( text );

    case '(':
        return SkipParameters( text );

    case '}':
    case ')':
        return false;
    }

    return true;
}


bool VariableList::fromScript( char **text )
{
    std::string  token;
    Variable    *variable;

    for ( ;; )
    {
        token = COM_Parse( text );

        if ( !*text )
        {
            break;
        }

        if ( token == "}" )
        {
            COM_RestoreParseSession( text );
            break;
        }

        variable = GetVariable( token );

        if ( !variable )
        {
            if ( !SkipValue( text ) )
            {
                return false;
            }
        }
        else if ( !variable->fromScript( text ) )
        {
            return false;
        }
    }

    return true;
}


void VariableList::Clear( void )
{
    Variable *variable;

    while ( m_head.m_next != &m_head )
    {
        variable = m_head.m_next;

        variable->Remove();

        set.erase( variable->GetName() );

        delete variable;
    }

#line 488
    assert( !set.size() );
}


void VariableList::CreateDefaultValues( void )
{
    Variable *variable;

    for ( variable = m_head.m_next; variable != &m_head; variable = variable->m_next )
    {
        variable->CreateDefaultValue();
    }
}


void VariableList::InitValues( Variable *owner )
{
    Variable *variable;

    for ( variable = m_head.m_next; variable != &m_head; variable = variable->m_next )
    {
        if ( variable->m_initExpr )
        {
            EmitObjectInfoList( variable, variable->m_initExpr->m_val, variable->m_initExpr->m_scope );
            variable->m_initExpr = 0;
        }

        if ( variable->m_value )
        {
            variable->m_value->InitValues( variable );
        }
    }
}


void VariableList::CopyFrom( VariableList *value )
{
    Variable *fromVar;
    Variable *variable;

#line 527
    assert( value );

    for ( fromVar = value->m_head.m_next; fromVar != &value->m_head; fromVar = fromVar->m_next )
    {
        assert( !fromVar->m_value );

        if ( fromVar->m_name == "" )
        {
            continue;
        }

        variable             = CreateVariable( fromVar->m_name, fromVar->m_type );
        variable->m_initExpr = fromVar->m_initExpr;
#ifndef CONVERTER
    }
}


// original name unknown
void VariableList::SetScopeModified( void )
{
    if ( m_owner )
    {
        m_owner->SetScopeModified();
#endif
    }
}


void VariableIndirect::CreateDefaultValue( void )
{
#line 550
    assertmsg( false, "VariableIndirect::CreateDefaultValue called" );
}


void VariableIndirect::DestroyValue( void )
{
    m_value = 0;
}
