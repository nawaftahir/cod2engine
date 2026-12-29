#include "TypeString.h"
#include "ValueString.h"


TypeString::TypeString( std::string defaultValue )
{
    m_default = defaultValue;
}


Value *TypeString::CreateDefaultValue( Variable *variable )
{
    return new ValueString( variable );
}


TypeString *TypeString::CastTypeString( void )
{
    return this;
}
