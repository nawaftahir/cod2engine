/* Original: e:\trees\asset_manager\asset_manager\TypeVoid.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00424c40 */
TypeVoid::TypeVoid()
{
}


/* 0x00424c60 */
Value *TypeVoid::CreateDefaultValue( Variable *variable )
{
#line 10
    assertmsg( false, "TypeVoid::CreateDefaultValue was called" );

    return 0;
}


/* 0x00424ca0, original name unknown */
TypeVoid *TypeVoid::CastTypeVoid( void )
{
    return this;
}
