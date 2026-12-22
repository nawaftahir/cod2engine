/* Original: e:\trees\asset_manager\asset_manager\TypeData.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00423540 */
TypeData::TypeData()
{
}


/* 0x00423560 */
Value *TypeData::CreateDefaultValue( Variable *variable )
{
    return new ValueData( variable );
}


/* 0x004235c0 */
TypeData *TypeData::CastTypeData( void )
{
    return this;
}
