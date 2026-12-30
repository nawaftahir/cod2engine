#include "TypeData.h"
#include "ValueData.h"


TypeData::TypeData()
{
}


Value *TypeData::CreateDefaultValue( Variable *variable )
{
    return new ValueData( variable );
}


TypeData *TypeData::CastTypeData( void )
{
    return this;
}
