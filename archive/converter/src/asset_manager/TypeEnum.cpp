#include "TypeEnum.h"
#include "ValueEnum.h"


TypeEnum::TypeEnum( const char **valueNames, int numValues )
{
    int i;

    if ( !valueNames )
    {
        m_values = 0;
    }
    else
    {
        m_values = new std::string[numValues];

        for ( i = 0; i < numValues; i++ )
        {
            m_values[i] = valueNames[i];
        }
    }

    m_count = numValues;
}


TypeEnum::~TypeEnum()
{
    delete[] m_values;
}


Value *TypeEnum::CreateDefaultValue( Variable *variable )
{
    return new ValueEnum( variable );
}


TypeEnum *TypeEnum::CastTypeEnum( void )
{
    return this;
}
