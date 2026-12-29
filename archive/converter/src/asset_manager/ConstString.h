#ifndef CONSTSTRING_H
#define CONSTSTRING_H

#include "Variable.h"


/* A string or number of an expression. */
class ConstString : public Variable
{
public:
    ConstString( std::string value );
    virtual void ValueUpdated( Variable *variable );
    virtual void Updated( void );

    std::string m_literal;
};

#endif
