/* Original: e:\trees\asset_manager\asset_manager\TypeEnum.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x004235f0 */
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


/* 0x00423730 */
TypeEnum::~TypeEnum()
{
    delete[] m_values;
}


/* 0x004237b0 */
Value *TypeEnum::CreateDefaultValue( Variable *variable )
{
    return new ValueEnum( variable );
}


/* 0x00423810 */
TypeEnum *TypeEnum::CastTypeEnum( void )
{
    return this;
}
