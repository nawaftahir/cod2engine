#ifndef VALUESCOPE_H
#define VALUESCOPE_H

#include "Value.h"

class VariableList;


class ValueScope : public Value
{
public:
    ValueScope( Variable *variable, VariableList *scope );
    virtual std::string  toScript( int indent );
    virtual bool         fromScript( char **text );
    virtual void         fromString( std::string value );

    VariableList *m_scope;
};

#endif
