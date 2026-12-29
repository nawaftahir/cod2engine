#ifndef VALUEMAP_H
#define VALUEMAP_H

#include "Value.h"
#include "Variable.h"


/* Any number of named entries of one type. */
class ValueMap : public Value
{
public:
    ValueMap( Variable *variable, Type *valueType );
    virtual ~ValueMap();
    virtual std::string  toScript( int indent );
    virtual bool         fromScript( char **text );
    virtual void         fromString( std::string value );
    virtual void         ProcessEvent( Command *command, Variable *variable );
    virtual void         InitValues( Variable *variable );

    void       Clear( void );
    Variable  *CreateEntry( std::string name );

    Type         *m_valueType;
    VariableList  m_list;
};

#endif
