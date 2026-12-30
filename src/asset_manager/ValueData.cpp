#include "ValueData.h"
#include "Type.h"
#include "parser.h"
#include "utils.h"
#include "q_import.h"
#include "assertive.h"


ValueData::ValueData( Variable *variable ) : Value( variable )
{
    assert( variable->m_type->CastTypeData() );

#ifndef CONVERTER
    m_list       = 0;
    m_eventTable = 0;
#else
    m_list = 0;
#endif

    Updated();
}


ValueData::~ValueData()
{
    ClearList();
}


std::string ValueData::toScript( int indent )
{
    std::string fileName;

    return ( m_fileName.length() ? "( \"" + ConvertToFileFormat( m_fileName ) + "\" )" : "" ) + "\n"
        + MakeTabs( indent ) + "{\n"
        + m_list->toScript( indent + 1 )
        + MakeTabs( indent ) + "}\n";
}


bool ValueData::fromScript( char **text )
{
    std::vector< Variable * >  params;
    std::string                token;

    token = COM_Parse( text );

    if ( token == "(" )
    {
        setFilename( COM_Parse( text ) );
        Updated();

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


void ValueData::fromString( std::string value )
{
#line 75
    assertmsg( false, "ValueData::fromString called" );
}


void ValueData::ClearList( void )
{
    delete m_list;
    m_list = 0;
#ifndef CONVERTER

    delete m_eventTable;
    m_eventTable = 0;
#endif
}


void ValueData::setFilename( std::string fileName )
{
    std::map< std::string, DefFile * >::iterator iter;

    if ( fileName == m_fileName )
    {
        return;
    }

    m_fileName = fileName;

    if ( !m_fileName.length() )
    {
        m_typeName = "";
        ClearList();
        return;
    }

    iter = g_defByFile.find( m_fileName );

    m_typeName = iter != g_defByFile.end() ? iter->second->name : "";

    ClearList();

#ifndef CONVERTER
    m_eventTable    = new eventTable_t;
#endif
    m_list          = new VariableList;
    m_list->m_owner = this;

    if ( !EmitDef( this ) )
    {
        ClearList();
        return;
    }
}


VariableListBase *ValueData::GetList( void )
{
    return this;
}


Variable *ValueData::GetVariable( std::string unsignedValue )
{
    return m_list->GetVariable( unsignedValue );
}


Variable *ValueData::CreateVariable( std::string name, Type *type )
{
#line 141
    assertmsg( false, "ValueData::CreateVariable called" );

    return 0;
}


std::string ValueData::getFilename( void )
{
    return m_fileName;
}
