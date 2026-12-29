#include "TypeStruct.h"
#include "ValueStruct.h"


TypeStruct::TypeStruct()
{
}


Value *TypeStruct::CreateDefaultValue( Variable *variable )
{
    return new ValueStruct( variable );
}


TypeStruct *TypeStruct::CastTypeStruct( void )
{
    return this;
}
