#ifndef VARIABLE_H
#define VARIABLE_H

#include <string>
#include <map>

#include "Object.h"
#include "parsetree.h"

class Type;
class Value;
class Variable;
class VariableList;


/* Gets told when a variable changes or goes away. */
class ValueListener
{
public:
    virtual void ValueUpdated( Variable *variable ) {}
    virtual void ValueDestroyed( Variable *variable );
};


/* Circular list, one node per listener. */
struct ValueListenerNode
{
    ValueListener      *m_listener;
    ValueListenerNode  *m_prev;
    ValueListenerNode  *m_next;
};


/* A parse node and the scope to resolve it in. */
struct InitExpr
{
    sval_u         m_val;
    VariableList  *m_scope;
};


class Variable : public Object, public ValueListener
{
public:
    Variable();
    virtual void ProcessEvent( Command *command );
    virtual ~Variable();
    virtual void CreateDefaultValue( void );
    virtual void DestroyValue( void );
    virtual void Updated( void );
    virtual void AddListener( ValueListener *listener );
    virtual void RemoveListener( ValueListener *listener );
    virtual void Destroy( void ) {}
    virtual void ValueUpdated( Variable *variable );

    std::string  toScript( int indent );
    bool         fromScript( char **text );
    void         fromString( std::string value );
    bool         HasValue( void );
    std::string  GetName( void );
    void         AddBefore( Variable *next );
    void         Remove( void );
    void         SetScopeModified( void );

    std::string         m_name;
    Type               *m_type;
    Value              *m_value;
    Variable           *m_prev;
    Variable           *m_next;
    InitExpr           *m_initExpr;
    VariableList       *m_scope;
    ValueListenerNode  *m_listeners;
    bool                m_archive;
    bool                m_modified;
};


/* A variable whose value comes from other variables. */
class VariableIndirect : public Variable
{
public:
    virtual void CreateDefaultValue( void );
    virtual void DestroyValue( void );
};


/* The result of an expression, gone with its last listener. */
class TempVariable : public Variable
{
public:
    virtual void RemoveListener( ValueListener *listener );
    virtual void Destroy( void ) { delete this; }
    virtual void ValueDestroyed( Variable *variable );
};


class VariableListBase
{
public:
    virtual Variable *GetVariable( std::string name ) = 0;
    virtual Variable *CreateVariable( std::string name, Type *type ) = 0;
};


class VariableList : public VariableListBase
{
public:
    VariableList();
    virtual Variable *GetVariable( std::string name );
    virtual Variable *CreateVariable( std::string name, Type *type );
    virtual ~VariableList();

    std::string  toScript( int indent );
    bool         fromScript( char **text );
    void         InitValues( Variable *owner );
    void         Clear( void );
    void         DuplicateVariable( std::string srcName, std::string dstName );
    Variable    *GetNextVariable( std::string name );
    void         RemoveVariable( std::string name );
    void         RenameVariable( std::string oldName, std::string newName );
    void         CreateDefaultValues( void );
    void         CopyFrom( VariableList *value );
    void         SetScopeModified( void );

    std::map< std::string, Variable * >  set;
    Variable                             m_head;
    Value                               *m_owner;
};

#endif
