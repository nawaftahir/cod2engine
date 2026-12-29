#ifndef TYPEREF_H
#define TYPEREF_H

#include "Type.h"


/* Stands for another type. */
class TypeIndirect : public Type
{
public:
    TypeIndirect();
    virtual Value        *CreateDefaultValue( Variable *variable );
    virtual TypeVoid     *CastTypeVoid( void );
    virtual TypeColor    *CastTypeColor( void );
    virtual TypeData     *CastTypeData( void );
    virtual TypeEnum     *CastTypeEnum( void );
    virtual TypeFloat    *CastTypeFloat( void );
    virtual TypeInteger  *CastTypeInteger( void );
    virtual TypeMap      *CastTypeMap( void );
    virtual TypeString   *CastTypeString( void );
    virtual TypeStruct   *CastTypeStruct( void );

    Type *m_type;
};


/* Creates a VariableRef. */
class TypeRef : public TypeIndirect
{
public:
    TypeRef( Type *type );
    virtual Variable *CreateVariable( void );
};


/* Creates a VariableDataname. */
class TypeDataname : public TypeIndirect
{
public:
    TypeDataname();
    virtual Variable *CreateVariable( void );
};

#endif
