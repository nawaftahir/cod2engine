#ifndef VALUECOLOR_H
#define VALUECOLOR_H

#ifndef CONVERTER
#include <windows.h>

#endif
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
#ifndef CONVERTER

    unsigned long GetColor( void ) // original name unknown
    {
        return RGB( m_value[0] * 255.0f, m_value[1] * 255.0f, m_value[2] * 255.0f );
    }
#endif

    float m_value[4];
};

#endif
