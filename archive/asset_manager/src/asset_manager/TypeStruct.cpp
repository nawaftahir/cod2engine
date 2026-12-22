/* Original: e:\trees\asset_manager\asset_manager\TypeStruct.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x004243e0 */
Value *TypeStruct::CreateDefaultValue( Variable *variable )
{
    return new ValueStruct( variable );
}


/* 0x00424440 */
TypeStruct *TypeStruct::CastTypeStruct( void )
{
    return this;
}


/* 0x00424b30 */
TypeStruct::TypeStruct()
{
}
