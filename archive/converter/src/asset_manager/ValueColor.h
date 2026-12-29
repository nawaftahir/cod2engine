#ifndef VALUECOLOR_H
#define VALUECOLOR_H

#include "Value.h"


class ValueColor : public Value
{
public:
    ValueColor( Variable *variable );
    ValueColor( float r, float g, float b, float a, Variable *variable );
    virtual std::string  toScript( int indent );
    virtual bool         fromScript( char **text );
    virtual void         fromString( std::string value );
    virtual std::string  CastString( void );

    void SetString( std::string value );
    void SetColor( unsigned long color );

    float m_value[4];
};

#endif
