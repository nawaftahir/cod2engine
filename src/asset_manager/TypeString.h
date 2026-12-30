#ifndef TYPESTRING_H
#define TYPESTRING_H

#include <string>

#include "Type.h"


class TypeString : public Type
{
public:
    TypeString( std::string defaultValue );
    virtual Value       *CreateDefaultValue( Variable *variable );
    virtual TypeString  *CastTypeString( void );

    std::string m_default;
};

#endif
