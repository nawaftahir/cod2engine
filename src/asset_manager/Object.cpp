#include "Object.h"
#ifndef CONVERTER
#include "assertive.h"
#endif


ObjectInfo::ObjectInfo( Object *object )
{
    m_object = object;
}


void ObjectInfo::Process( void )
{
    std::vector< Command * >::iterator it;

    for ( it = m_commands.begin(); it != m_commands.end(); it++ )
    {
        m_object->ProcessEvent( *it );
#ifndef CONVERTER
    }
}


// original name unknown
ObjectInfo *Object::AddEvent( eventTable_t *eventTable, std::string name )
{
    ObjectInfo                   *info;
    std::vector< ObjectInfo * >  *infos;
    eventTable_t::iterator        it;

#line 24
    assert( eventTable );

    info           = new ObjectInfo( this );
    info->m_object = this;

    it = eventTable->find( name );

    if ( it == eventTable->end() )
    {
        infos                   = new std::vector< ObjectInfo * >;
        ( *eventTable )[ name ] = infos;
    }
    else
    {
        infos = it->second;
    }

    infos->push_back( info );

    return info;
}


// original name unknown
void FireEvent( eventTable_t *eventTable, std::string name )
{
    eventTable_t::iterator                  it;
    std::vector< ObjectInfo * >::iterator   info;

    it = eventTable->find( name );

    if ( it == eventTable->end() )
    {
        return;
    }

    for ( info = it->second->begin(); info != it->second->end(); info++ )
    {
        ( *info )->Process();
#endif
    }
}
