/* Original: e:\trees\asset_manager\asset_manager\Variable.cpp */

#include <stdio.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"

std::string         g_missingName;       /* 0x00465a5c */
Variable           *archiveData;        /* 0x00465a58 */


static bool SkipBraces( char **text );


/* 0x0042cc80 */
Variable::Variable()
{
    m_listeners = 0;
    m_scope     = 0;
    m_value     = 0;
    m_type      = 0;
    m_events    = 0;
    m_archive   = false;
    m_modified  = false;
    m_next      = this;
    m_prev      = this;
}


/* 0x0042d390 */
Variable::~Variable()
{
    while ( m_listeners )
    {
        m_listeners->m_listener->OnDestroy( this );
    }

    SetScopeModified();

    if ( m_value )
    {
        delete m_value;
        m_value = 0;
    }

#line 39
    assert( m_prev == this );
    assert( m_next == this );
}


/* 0x0042bb80, original name unknown */
void VariableListener::OnDestroy( Variable *variable )
{
    variable->RemoveListener( this );
}


/* 0x0042bb90, original name unknown */
void Variable::DestroyValue( void )
{
    if ( m_value )
    {
        delete m_value;
        m_value = 0;
    }
}


/* 0x0042bbb0, original name unknown */
void Variable::InsertBefore( Variable *next )
{
    m_prev               = next->m_prev;
    m_next               = next;
    next->m_prev->m_next = this;
    next->m_prev         = this;
}


/* 0x0042bbd0, original name unknown */
void Variable::Unlink( void )
{
    m_prev->m_next = m_next;
    m_next->m_prev = m_prev;
    m_prev         = this;
    m_next         = this;
}


/* 0x0042bbf0 */
std::string Variable::GetName( void )
{
    return m_name;
}


/* 0x0042bc20, original name unknown */
void Variable::AddListener( VariableListener *listener )
{
    listenerNode_t *newListener;

    newListener = new listenerNode_t();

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


/* 0x0042bc80, original name unknown */
void Variable::RemoveListener( VariableListener *listener )
{
    listenerNode_t *oldListener;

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


/* 0x0042bd20 */
void Variable::CreateDefaultValue( void )
{
#line 164
    assert( !m_value );

    m_value = m_type->CreateDefaultValue( this );
}


/* 0x0042bd80 */
void Variable::SetValue( std::string value )
{
    m_value->fromString( value );
}


/* 0x0042e860 */
void Variable::SetModified( void )
{
    std::vector< VariableListener * >            listeners;
    std::vector< VariableListener * >::iterator  it;
    listenerNode_t                              *node;

    SetScopeModified();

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
            ( *it )->OnChange( this );
        }
    }
}


/* 0x0042bdf0 */
bool Variable::fromScript( char **text )
{
    return m_value->fromScript( text );
}


/* 0x0042be00, original name unknown */
bool Variable::HasValue( void )
{
    return m_value && m_type->m_hasValue;
}


/* 0x0042be20, original name unknown */
void Variable::HandleEvent( Command *command )
{
#line 197
    assert( m_value );

    if ( command->name == "archive" )
    {
        archiveData = this;
        m_archive   = true;
        return;
    }

    m_value->HandleEvent( command, this );
}


/* 0x0042ccd0, original name unknown */
void Variable::SetScopeModified( void )
{
    m_modified = true;

    if ( m_scope )
    {
        m_scope->SetScopeModified();
    }
}


/* 0x0042ccf0 */
std::string Variable::toScript( int indent )
{
    if ( !HasValue() )
    {
        return "";
    }

    return Indent( indent ) + std::string( "\"" ) + EscapeString( m_name ) + "\" " + m_value->toScript( indent );
}


/* 0x0042bea0, original name unknown */
void Variable::OnChange( Variable *variable )
{
    SetModified();
}


/* 0x0042beb0, original name unknown */
void Op::RemoveListener( VariableListener *listener )
{
    Variable::RemoveListener( listener );

    if ( !m_listeners )
    {
        delete this;
    }
}


/* 0x0042bee0, original name unknown */
void Op::OnDestroy( Variable *variable )
{
    delete this;
}


/* 0x0042f0d0 */
VariableScope::VariableScope()
{
    m_owner = 0;
}


/* 0x0042f180 */
VariableScope::~VariableScope()
{
    Clear();
}


/* 0x0042eac0 */
Variable *VariableScope::CreateVariable( std::string name, Type *type )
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

    variable->InsertBefore( &m_head );

    variable->m_type = type;

    return variable;
}


/* 0x0042ec50, original name unknown */
void VariableScope::RemoveVariable( std::string name )
{
    std::map< std::string, Variable * >::iterator  iter;
    Variable                                      *variable;

    iter = set.find( name );
#line 257
    assert( iter != set.end() );

    variable = iter->second;
#line 260
    assert( variable );

    variable->Unlink();

    set.erase( name );

    delete variable;
}


/* 0x0042eda0, original name unknown */
void VariableScope::RenameVariable( std::string oldName, std::string newName )
{
    std::map< std::string, Variable * >::iterator  iter;
    Variable                                      *variable;

#line 271
    assert( !GetVariable(newName) );

    iter = set.find( oldName );
#line 274
    assert( iter != set.end() );

    variable = iter->second;
#line 277
    assert( variable );

    set.erase( oldName );
    set[newName] = variable;

    variable->m_name = newName;
}


/* 0x0042dcd0, original name unknown */
void VariableScope::CopyVariable( std::string srcName, std::string dstName )
{
    std::map< std::string, Variable * >::iterator  iter;
    Variable                                      *variable;
    std::string                                    script;

    iter = set.find( srcName );
#line 291
    assert( iter != set.end() );

    variable = iter->second;
#line 294
    assert( variable );

    script = variable->m_value->toScript( 0 );

    iter = set.find( dstName );
#line 299
    assert( iter != set.end() );

    variable = iter->second;
#line 302
    assert( variable );

    char *text = (char *)script.c_str();
    variable->fromScript( &text );
}


/* 0x0042df20, original name unknown */
Variable *VariableScope::GetNeighbor( std::string name )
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


/* 0x0042e0a0 */
Variable *VariableScope::GetVariable( std::string name )
{
    std::map< std::string, Variable * >::iterator iter;

    iter = set.find( name );

    if ( iter != set.end() )
    {
        return iter->second;
    }

    g_missingName = name;

    return 0;
}


/* 0x0042ced0 */
std::string VariableScope::toScript( int indent )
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


/* 0x0042bf00 */
static bool SkipParens( char **text )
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
            if ( !SkipBraces( text ) )
            {
                return false;
            }
            break;

        case '}':
            return false;

        case '(':
            if ( !SkipParens( text ) )
            {
                return false;
            }
            break;

        case ')':
            return true;
        }
    }
}


/* 0x0042c060 */
static bool SkipBraces( char **text )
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
            if ( !SkipBraces( text ) )
            {
                return false;
            }
            break;

        case '}':
            return true;

        case '(':
            if ( !SkipParens( text ) )
            {
                return false;
            }
            break;

        case ')':
            return false;
        }
    }
}


/* 0x0042c1c0 */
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
        return SkipBraces( text );

    case '(':
        return SkipParens( text );

    case '}':
    case ')':
        return false;
    }

    return true;
}


/* 0x0042c350 */
bool VariableScope::fromScript( char **text )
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


/* 0x0042c470, original name unknown. Nothing calls it. */
void VariableScope::CreateDefaultValues( void )
{
    Variable *variable;

    for ( variable = m_head.m_next; variable != &m_head; variable = variable->m_next )
    {
        variable->CreateDefaultValue();
    }
}


/* 0x0042ef40, original name unknown */
void VariableScope::Clear( void )
{
    Variable *variable;

    while ( m_head.m_next != &m_head )
    {
        variable = m_head.m_next;

        variable->Unlink();

        set.erase( variable->GetName() );

        delete variable;
    }

#line 488
    assert( !set.size() );
}


/* 0x0042c4a0 */
void VariableScope::Finalize( Variable *owner )
{
    Variable *variable;

    for ( variable = m_head.m_next; variable != &m_head; variable = variable->m_next )
    {
        if ( variable->m_events )
        {
            EmitInfoList( variable, variable->m_events->m_val, variable->m_events->m_scope );
            variable->m_events = 0;
        }

        if ( variable->m_value )
        {
            variable->m_value->Finalize( variable );
        }
    }
}


/* 0x0042c4f0, original name unknown. Declares the variables of another scope here. */
void VariableScope::CopyDeclarations( VariableScope *value )
{
    Variable *fromVar;

#line 527
    assert( value );

    for ( fromVar = value->m_head.m_next; fromVar != &value->m_head; fromVar = fromVar->m_next )
    {
#line 531
        assert( !fromVar->m_value );

        if ( fromVar->m_name == "" )
        {
            continue;
        }

        CreateVariable( fromVar->m_name, fromVar->m_type )->m_events = fromVar->m_events;
    }
}


/* 0x0042c5d0, original name unknown */
void VariableScope::SetScopeModified( void )
{
    if ( m_owner )
    {
        m_owner->SetScopeModified();
    }
}


/* 0x0042c5e0 */
void VariableIndirect::CreateDefaultValue( void )
{
#line 550
    assertmsg( false, "VariableIndirect::CreateDefaultValue called" );
}


/* 0x0042c620, original name unknown */
void VariableIndirect::DestroyValue( void )
{
    m_value = 0;
}
