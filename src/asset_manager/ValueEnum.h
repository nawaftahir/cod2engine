#ifndef VALUEENUM_H
#define VALUEENUM_H

#include "Value.h"


class ValueEnum : public Value
{
public:
    ValueEnum( Variable *variable );
    ValueEnum( std::string value, Variable *variable );
    virtual std::string  toScript( int indent );
    virtual bool         fromScript( char **text );
    virtual void         fromString( std::string value );
    virtual std::string  CastString( void );

    void         SetValue( std::string value );
    std::string  GetValue( void ) { return m_value; }

    std::string m_value;
};

#endif
