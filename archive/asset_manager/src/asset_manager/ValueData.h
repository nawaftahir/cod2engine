#ifndef VALUEDATA_H
#define VALUEDATA_H

#include "Value.h"
#include "Variable.h"


/* An asset: the def file that describes it and the variables that file creates. */
class ValueData : public Value, public ValueListener, public VariableListBase
{
public:
    ValueData( Variable *variable );
    virtual ~ValueData();
    virtual std::string        toScript( int indent );
    virtual bool               fromScript( char **text );
    virtual void               fromString( std::string value );
    virtual VariableListBase  *GetList( void );
    virtual Variable          *GetVariable( std::string name );
    virtual Variable          *CreateVariable( std::string name, Type *type );

    std::string  getFilename( void );
    void         setFilename( std::string fileName );
    void         ClearList( void );

    std::string    m_typeName;
    VariableList  *m_list;
    std::string    m_fileName;
    eventTable_t  *m_eventTable;
};

#endif
