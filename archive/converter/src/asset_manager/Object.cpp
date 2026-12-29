#include "Object.h"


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
    }
}
