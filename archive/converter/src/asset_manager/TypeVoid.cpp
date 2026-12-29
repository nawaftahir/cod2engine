#include "TypeVoid.h"
#include "assertive.h"


TypeVoid::TypeVoid()
{
}


Value *TypeVoid::CreateDefaultValue( Variable *variable )
{
#line 10
    assertmsg( false, "TypeVoid::CreateDefaultValue was called" );

    return 0;
}


TypeVoid *TypeVoid::CastTypeVoid( void )
{
    return this;
}
