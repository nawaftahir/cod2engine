#ifndef VALUEINTEGER_H
#define VALUEINTEGER_H

#include "Value.h"


class ValueInteger : public Value
{
public:
    ValueInteger( Variable *variable );
    ValueInteger( int value, Variable *variable );
    virtual std::string  toScript( int indent );
    virtual bool         fromScript( char **text );
    virtual void         fromString( std::string value );
    virtual std::string  CastString( void );

    void  SetValue( int value );
    int   GetValue( void ) { return m_value; }

    int m_value;
};

#endif
