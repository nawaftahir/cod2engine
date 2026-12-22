/* Original: e:\trees\asset_manager\asset_manager\Object.cpp */

#include "Object.h"
#include "assertive.h"


/* 0x0040f3c0, original name unknown */
void Event::Fire( void )
{
    std::vector< Command * >::iterator it;

    for ( it = m_commands.begin(); it != m_commands.end(); it++ )
    {
        m_object->HandleEvent( *it );
    }
}


/* 0x0040fb00 */
Event::Event( Object *object )
{
    m_object = object;
}


/* 0x0040fdd0, original name unknown */
Event *Object::AddEvent( eventTable_t *eventTable, std::string name )
{
    Event                  *event;
    std::vector< Event * > *events;
    eventTable_t::iterator  it;

#line 24
    assert( eventTable );

    event           = new Event( this );
    event->m_object = this;

    it = eventTable->find( name );

    if ( it == eventTable->end() )
    {
        events                  = new std::vector< Event * >;
        ( *eventTable )[ name ] = events;
    }
    else
    {
        events = it->second;
    }

    events->push_back( event );

    return event;
}


/* 0x0040f8a0, original name unknown */
void FireEvent( eventTable_t *eventTable, std::string name )
{
    eventTable_t::iterator           it;
    std::vector< Event * >::iterator event;

    it = eventTable->find( name );

    if ( it == eventTable->end() )
    {
        return;
    }

    for ( event = it->second->begin(); event != it->second->end(); event++ )
    {
        ( *event )->Fire();
    }
}
