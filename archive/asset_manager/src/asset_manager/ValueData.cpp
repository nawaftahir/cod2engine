/* Original: e:\trees\asset_manager\asset_manager\ValueData.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x00428270 */
ValueData::ValueData( Variable *variable ) : Value( variable )
{
#line 11
    assert( variable->m_type->CastTypeData() );

    m_list = 0;
    m_eventTable = 0;

    SetModified();
}


/* 0x00428070 */
void ValueData::fromString( std::string value )
{
#line 75
    assertmsg( false, "ValueData::fromString called" );
}


/* 0x004280c0, original name unknown */
VariableSpace *ValueData::GetSpace( void )
{
    return this;
}


/* 0x004280d0 */
Variable *ValueData::GetVariable( std::string name )
{
    return m_list->GetVariable( name );
}


/* 0x00428140 */
Variable *ValueData::CreateVariable( std::string name, Type *type )
{
#line 141
    assertmsg( false, "ValueData::CreateVariable called" );

    return 0;
}


/* 0x004281a0, original name unknown */
std::string ValueData::GetFileName( void )
{
    return m_fileName;
}


/* 0x00428350 */
std::string ValueData::toScript( int indent )
{
    std::string fileName;

    return ( m_fileName.size() ? "( \"" + EscapeString( m_fileName ) + "\" )" : "" ) + "\n"
        + Indent( indent ) + "{\n"
        + m_list->toScript( indent + 1 )
        + Indent( indent ) + "}\n";
}


/* 0x00428d10, original name unknown */
void ValueData::Clear( void )
{
    delete m_list;
    m_list = 0;

    delete m_eventTable;
    m_eventTable = 0;
}


/* 0x00428d50 */
void ValueData::setFilename( std::string fileName )
{
    defFileMap_t::iterator iter;

    if ( fileName == m_fileName )
    {
        return;
    }

    m_fileName = fileName;

    if ( !m_fileName.size() )
    {
        m_typeName = "";
        Clear();
        return;
    }

    iter = g_defFiles.find( m_fileName );

    m_typeName = iter != g_defFiles.end() ? iter->second->name : "";

    Clear();

    m_eventTable     = new eventTable_t;
    m_list          = new VariableScope;
    m_list->m_owner = this;

    if ( !EmitDef( this ) )
    {
        Clear();
    }
}


/* 0x00428eb0 */
ValueData::~ValueData()
{
    Clear();
}


/* 0x00428f80 */
bool ValueData::fromScript( char **text )
{
    std::vector< Variable * > unused;
    std::string             token;

    token = COM_Parse( text );

    if ( token == "(" )
    {
        setFilename( COM_Parse( text ) );
        SetModified();

        token = COM_Parse( text );

        if ( token != ")" )
        {
            return false;
        }

        token = COM_Parse( text );
    }
    else
    {
        setFilename( "" );
    }

    if ( token != "{" )
    {
        return false;
    }

    if ( !m_list || !m_list->fromScript( text ) )
    {
        return false;
    }

    token = COM_Parse( text );

    if ( token != "}" )
    {
        return false;
    }

    return true;
}
