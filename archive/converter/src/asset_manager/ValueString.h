#ifndef VALUESTRING_H
#define VALUESTRING_H

#include "Value.h"


class ValueString : public Value
{
public:
    ValueString( Variable *variable );
    virtual std::string  toScript( int indent );
    virtual bool         fromScript( char **text );
    virtual void         fromString( std::string value );
    virtual std::string  CastString( void );

    std::string GetValue( void ) { return m_value; }

    std::string m_value;
};

#endif
