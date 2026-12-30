#ifndef TYPE_H
#define TYPE_H

class TypeColor;
class TypeData;
class TypeEnum;
class TypeFloat;
class TypeInteger;
class TypeMap;
class TypeString;
class TypeStruct;
class TypeVoid;
class Value;
class Variable;
struct InitExpr;


class Type
{
public:
    Type();
    virtual ~Type();
    virtual Value        *CreateDefaultValue( Variable *variable ) = 0;
    virtual Variable     *CreateVariable( void );
    virtual TypeVoid     *CastTypeVoid( void );
    virtual TypeColor    *CastTypeColor( void );
    virtual TypeData     *CastTypeData( void );
    virtual TypeEnum     *CastTypeEnum( void );
    virtual TypeFloat    *CastTypeFloat( void );
    virtual TypeInteger  *CastTypeInteger( void );
    virtual TypeMap      *CastTypeMap( void );
    virtual TypeString   *CastTypeString( void );
    virtual TypeStruct   *CastTypeStruct( void );

    bool       m_hasValue;
    InitExpr  *m_param;
};

#endif
