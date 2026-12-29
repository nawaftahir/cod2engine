#ifndef VALUEFLOAT_H
#define VALUEFLOAT_H

#include "Value.h"


class ValueFloat : public Value
{
public:
    ValueFloat( Variable *variable );
    ValueFloat( double value, Variable *variable );
    virtual std::string  toScript( int indent );
    virtual bool         fromScript( char **text );
    virtual void         fromString( std::string value );
    virtual std::string  CastString( void );

    void    SetValue( double value );
    double  GetValue( void ) { return m_value; }

    double m_value;
};

#endif
