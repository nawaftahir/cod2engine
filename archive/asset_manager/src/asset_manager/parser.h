/* Original: e:\trees\asset_manager\asset_manager\parser.h (name from the converter tree) */

#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <map>

#include "assertive.h"
#include "node.h"
#include "Object.h"

class Type;
class TypeColor;
class TypeData;
class TypeEnum;
class TypeFloat;
class TypeInt;
class TypeMap;
class TypeRef;
class TypeString;
class TypeStruct;
class TypeVoid;
class Value;
class VariableScope;
class ValueData;


/* Original name unknown. */
class VariableListener
{
public:
    virtual void OnChange( Variable *variable ) {}
    virtual void OnDestroy( Variable *variable );
};


/* Original name unknown. Circular list, one node per listener. */
struct listenerNode_t
{
    VariableListener *m_listener;
    listenerNode_t   *m_prev;
    listenerNode_t   *m_next;
};


/* Original name unknown. A parse node and the scope to resolve it in. */
struct parseInfo_t
{
    parseVal_t     m_val;
    VariableScope *m_scope;
};


class Variable : public Object, public VariableListener
{
public:
    Variable();
    virtual void HandleEvent( Command *command );
    virtual ~Variable();
    virtual void CreateDefaultValue( void );
    virtual void DestroyValue( void );
    virtual void SetModified( void );
    virtual void AddListener( VariableListener *listener );
    virtual void RemoveListener( VariableListener *listener );
    virtual void Release( void ) {}
    virtual void OnChange( Variable *variable );

    std::string  toScript( int indent );
    bool         fromScript( char **text );
    bool         HasValue( void );
    std::string  GetName( void );
    void         SetScopeModified( void );
    void         SetValue( std::string value );

    void InsertBefore( Variable *next );
    void Unlink( void );

    std::string      m_name;        /* +0x08 */
    Type            *m_type;        /* +0x24 */
    Value           *m_value;       /* +0x28 */
    Variable        *m_prev;        /* +0x2c */
    Variable        *m_next;        /* +0x30 */
    parseInfo_t     *m_events;      /* +0x34 */
    VariableScope      *m_scope;       /* +0x38 */
    listenerNode_t  *m_listeners;   /* +0x3c */
    bool             m_archive;     /* +0x40 */
    bool             m_modified;    /* +0x41 */
};


/* A variable whose value belongs to another variable. */
class VariableIndirect : public Variable
{
public:
    virtual void CreateDefaultValue( void );
    virtual void DestroyValue( void );
};


/* Original name unknown. */
class VariableSpace
{
public:
    virtual Variable *GetVariable( std::string name ) = 0;
    virtual Variable *CreateVariable( std::string name, Type *type ) = 0;
};


/* Original name unknown. */
class VariableScope : public VariableSpace
{
public:
    VariableScope();
    virtual Variable *GetVariable( std::string name );
    virtual Variable *CreateVariable( std::string name, Type *type );
    virtual ~VariableScope();

    std::string toScript( int indent );
    bool        fromScript( char **text );
    void        CreateDefaultValues( void );
    void        Finalize( Variable *variable );
    void        CopyDeclarations( VariableScope *value );
    void        SetScopeModified( void );
    void        CopyVariable( std::string srcName, std::string dstName );
    Variable   *GetNeighbor( std::string name );
    void        RemoveVariable( std::string name );
    void        RenameVariable( std::string oldName, std::string newName );
    void        Clear( void );

    std::map< std::string, Variable * > set;        /* +0x04 */
    Variable                            m_head;     /* +0x10 */
    Value                              *m_owner;    /* +0x54 */
};


class Value
{
public:
    Value( Variable *variable );
    virtual ~Value();
    virtual std::string    toScript( int indent ) = 0;
    virtual bool           fromScript( char **text ) = 0;
    virtual void           fromString( std::string value ) = 0;
    virtual void           HandleEvent( Command *command, Variable *variable );
    virtual std::string    toString( void );
    virtual void           Finalize( Variable *variable );
    virtual void           SetModified( void );
    virtual VariableSpace *GetSpace( void )
    {
#line 31 "e:\\trees\\asset_manager\\asset_manager\\Value.h"
        assertmsg( false, "bad type" );
        return 0;
    }

    void        SetScopeModified( void );

    Variable *m_parent;     /* +0x04 */
};


class ValueColor : public Value
{
public:
    ValueColor( Variable *variable );
    ValueColor( float r, float g, float b, float a, Variable *variable );
    virtual std::string toScript( int indent );
    virtual bool        fromScript( char **text );
    virtual void        fromString( std::string value );
    virtual std::string toString( void );

    void SetColor( std::string value );
    void SetColor( unsigned long color );

    unsigned long GetColor( void )
    {
        return ( ( ( (unsigned char)( m_value[2] * 255.0f ) << 8 ) | (unsigned char)( m_value[1] * 255.0f ) ) << 8 ) | (unsigned char)( m_value[0] * 255.0f );
    }

    float m_value[4];       /* +0x08 */
};


class ValueData : public Value, public VariableListener, public VariableSpace
{
public:
    ValueData( Variable *variable );
    virtual ~ValueData();
    virtual std::string    toScript( int indent );
    virtual bool           fromScript( char **text );
    virtual void           fromString( std::string value );
    virtual VariableSpace *GetSpace( void );
    virtual Variable      *GetVariable( std::string name );
    virtual Variable      *CreateVariable( std::string name, Type *type );

    std::string GetFileName( void );
    void        setFilename( std::string fileName );
    void        Clear( void );

    std::string                      m_typeName;  /* +0x10 */
    VariableScope                   *m_list;            /* +0x2c, name from the CoD4 assert */
    std::string                      m_fileName;        /* +0x30 */
    eventTable_t                    *m_eventTable;      /* +0x4c */
};


class ValueEnum : public Value
{
public:
    ValueEnum( Variable *variable );
    ValueEnum( std::string value, Variable *variable );
    virtual std::string toScript( int indent );
    virtual bool        fromScript( char **text );
    virtual void        fromString( std::string value );
    virtual std::string toString( void );

    void SetEnum( std::string value );

    std::string GetText( void ) { return m_value; }

    std::string m_value;    /* +0x08 */
};


class ValueInt : public Value
{
public:
    ValueInt( Variable *variable );
    ValueInt( int value, Variable *variable );
    virtual std::string toScript( int indent );
    virtual bool        fromScript( char **text );
    virtual void        fromString( std::string value );
    virtual std::string toString( void );

    void SetInt( int value );
    int  GetInt( void ) { return m_value; }

    int m_value;            /* +0x08 */
};


class ValueMap : public Value
{
public:
    ValueMap( Variable *variable, Type *valueType );
    virtual ~ValueMap();
    virtual std::string toScript( int indent );
    virtual bool        fromScript( char **text );
    virtual void        fromString( std::string value );
    virtual void        HandleEvent( Command *command, Variable *variable );
    virtual void        Finalize( Variable *variable );

    void      Clear( void );
    Variable *AddEntry( std::string name );

    Type          *m_valueType;     /* +0x08 */
    VariableScope  m_scope;         /* +0x0c */
};


class ValueScope : public Value
{
public:
    ValueScope( Variable *variable, VariableScope *scope );
    virtual std::string toScript( int indent );
    virtual bool        fromScript( char **text );
    virtual void        fromString( std::string value );

    VariableScope *m_scope;     /* +0x08 */
};


class ValueString : public Value
{
public:
    ValueString( Variable *variable );
    virtual std::string toScript( int indent );
    virtual bool        fromScript( char **text );
    virtual void        fromString( std::string value );
    virtual std::string toString( void );

    std::string GetText( void ) { return m_value; }

    std::string m_value;    /* +0x08 */
};


class ValueStruct : public Value
{
public:
    ValueStruct( Variable *variable );
    virtual std::string    toScript( int indent );
    virtual bool           fromScript( char **text );
    virtual void           fromString( std::string value );
    virtual void           Finalize( Variable *variable );
    virtual VariableSpace *GetSpace( void );

    void CopyDeclarations( ValueStruct *value );

    VariableScope m_scope;      /* +0x08 */
};


class Type
{
public:
    Type();
    virtual ~Type();

    virtual Value      *CreateDefaultValue( Variable *variable ) = 0;
    virtual Variable   *CreateVariable( void );
    virtual TypeVoid   *CastTypeVoid( void );
    virtual TypeColor  *CastTypeColor( void );
    virtual TypeData   *CastTypeData( void );
    virtual TypeEnum   *CastTypeEnum( void );
    virtual TypeFloat  *CastTypeFloat( void );
    virtual TypeInt    *CastTypeInteger( void );
    virtual TypeMap    *CastTypeMap( void );
    virtual TypeString *CastTypeString( void );
    virtual TypeStruct *CastTypeStruct( void );

    bool m_hasValue;        /* +0x04 */

    parseInfo_t *m_param;   /* +0x08, name from the TypeRef.cpp asserts */
};


class TypeColor : public Type
{
public:
    TypeColor( float red, float green, float blue, float alpha );
    virtual Value     *CreateDefaultValue( Variable *variable );
    virtual TypeColor *CastTypeColor( void );

    float m_default[4];     /* +0x0c */
};


class TypeData : public Type
{
public:
    TypeData();
    virtual Value    *CreateDefaultValue( Variable *variable );
    virtual TypeData *CastTypeData( void );
};


class TypeEnum : public Type
{
public:
    TypeEnum( const char **valueNames, int numValues );
    virtual ~TypeEnum();
    virtual Value    *CreateDefaultValue( Variable *variable );
    virtual TypeEnum *CastTypeEnum( void );

    std::string *m_values;   /* +0x0c */
    int          m_count;   /* +0x10 */
};


class TypeFloat : public Type
{
public:
    TypeFloat( float defaultValue, float minValue, float maxValue );
    virtual Value     *CreateDefaultValue( Variable *variable );
    virtual TypeFloat *CastTypeFloat( void );

    float GetMin( void ) { return m_min; }
    float GetMax( void ) { return m_max; }

    float m_min;            /* +0x0c */
    float m_max;            /* +0x10 */
    float m_default;        /* +0x14 */
};


class ValueFloat : public Value
{
public:
    ValueFloat( Variable *variable );
    ValueFloat( double value, Variable *variable );
    virtual std::string toScript( int indent );
    virtual bool        fromScript( char **text );
    virtual void        fromString( std::string value );
    virtual std::string toString( void );

    void   SetFloat( double value );
    double GetFloat( void ) { return m_value; }

    double m_value;         /* +0x08 */
};


class TypeInt : public Type
{
public:
    TypeInt( int defaultValue, int minValue, int maxValue );
    virtual Value   *CreateDefaultValue( Variable *variable );
    virtual TypeInt *CastTypeInteger( void );

    int GetMin( void ) { return m_min; }
    int GetMax( void ) { return m_max; }

    int m_min;              /* +0x0c */
    int m_max;              /* +0x10 */
    int m_default;          /* +0x14 */
};


class TypeMap : public Type
{
public:
    TypeMap();
    TypeMap( Type *valueType );
    virtual Value   *CreateDefaultValue( Variable *variable );
    virtual TypeMap *CastTypeMap( void );

    Type *m_type;           /* +0x0c */
};


/* A type that stands for the type of another variable. */
class TypeIndirect : public Type
{
public:
    TypeIndirect();
    virtual Value      *CreateDefaultValue( Variable *variable );
    virtual TypeVoid   *CastTypeVoid( void );
    virtual TypeColor  *CastTypeColor( void );
    virtual TypeData   *CastTypeData( void );
    virtual TypeEnum   *CastTypeEnum( void );
    virtual TypeFloat  *CastTypeFloat( void );
    virtual TypeInt    *CastTypeInteger( void );
    virtual TypeMap    *CastTypeMap( void );
    virtual TypeString *CastTypeString( void );
    virtual TypeStruct *CastTypeStruct( void );

    Type *m_type;           /* +0x0c */
};


class TypeRef : public TypeIndirect
{
public:
    TypeRef( Type *type );
    virtual Variable *CreateVariable( void );
};


/* Named after VariableDataname, which it creates. */
class TypeDataname : public TypeIndirect
{
public:
    TypeDataname();
    virtual Variable *CreateVariable( void );
};


/* Named after ValueScope, which it creates. */
class TypeScope : public Type
{
public:
    TypeScope( VariableScope *scope );
    virtual Value *CreateDefaultValue( Variable *variable );

    VariableScope *m_scope;     /* +0x0c */
};


class TypeString : public Type
{
public:
    TypeString( std::string defaultValue );
    virtual Value      *CreateDefaultValue( Variable *variable );
    virtual TypeString *CastTypeString( void );

    std::string m_default;  /* +0x0c */
};


class TypeStruct : public Type
{
public:
    TypeStruct();
    virtual Value      *CreateDefaultValue( Variable *variable );
    virtual TypeStruct *CastTypeStruct( void );

    std::map< std::string, Type * > m_members;      /* +0x0c */
};


class TypeVoid : public Type
{
public:
    TypeVoid();
    virtual Value    *CreateDefaultValue( Variable *variable );
    virtual TypeVoid *CastTypeVoid( void );
};


/* Follows the value of a "dataname" variable. */
class VariableDataname : public VariableIndirect
{
public:
    VariableDataname( Variable *dataVar );
    virtual ~VariableDataname();
    virtual void SetModified( void );
    virtual void OnChange( Variable *variable );
    virtual void OnDestroy( Variable *variable );

    Variable *m_dataVar;    /* +0x44 */
};


/* The entry of a map variable picked by a selection variable. */
class VariableRef : public VariableIndirect
{
public:
    VariableRef( Variable *mapVar, Variable *selVar );
    virtual ~VariableRef();
    virtual void SetModified( void );
    virtual void OnChange( Variable *variable );
    virtual void OnDestroy( Variable *variable );

    Variable *m_mapVar;     /* +0x44 */
    Variable *m_selVar;     /* +0x48 */
};


/* Base of the expression operators. */
class Op : public Variable
{
public:
    virtual void RemoveListener( VariableListener *listener );
    virtual void Release( void ) { delete this; }
    virtual void OnDestroy( Variable *variable );
};


class OpConditional : public Op
{
public:
    OpConditional( Variable *var1, Variable *var2, Variable *var3 );
    virtual ~OpConditional();
    virtual void SetModified( void );
    virtual void OnChange( Variable *variable );

    Variable *m_var1;       /* +0x44 */
    Variable *m_var2;       /* +0x48 */
    Variable *m_var3;       /* +0x4c */
};


class OpEquality : public Op
{
public:
    OpEquality( Variable *var1, Variable *var2 );
    virtual ~OpEquality();
    virtual void SetModified( void );
    virtual void OnChange( Variable *variable );

    Variable *m_var1;       /* +0x44 */
    Variable *m_var2;       /* +0x48 */
};


class OpInequality : public Op
{
public:
    OpInequality( Variable *var1, Variable *var2 );
    virtual ~OpInequality();
    virtual void SetModified( void );
    virtual void OnChange( Variable *variable );

    Variable *m_var1;       /* +0x44 */
    Variable *m_var2;       /* +0x48 */
};


class OpLogicalAnd : public Op
{
public:
    OpLogicalAnd( Variable *var1, Variable *var2 );
    virtual ~OpLogicalAnd();
    virtual void SetModified( void );
    virtual void OnChange( Variable *variable );

    Variable *m_var1;       /* +0x44 */
    Variable *m_var2;       /* +0x48 */
    Value    *m_result;     /* +0x4c */
};


class OpLogicalOr : public Op
{
public:
    OpLogicalOr( Variable *var1, Variable *var2 );
    virtual ~OpLogicalOr();
    virtual void SetModified( void );
    virtual void OnChange( Variable *variable );

    Variable *m_var1;       /* +0x44 */
    Variable *m_var2;       /* +0x48 */
    Value    *m_result;     /* +0x4c */
};


/* The NULL literal. Original name unknown. */
class VariableNull : public Variable
{
public:
    VariableNull();
    virtual void OnChange( Variable *variable );
    virtual void SetModified( void );
};


/* A string literal. Original name unknown. */
class VariableLiteral : public Variable
{
public:
    VariableLiteral( std::string value );
    virtual void OnChange( Variable *variable );
    virtual void SetModified( void );

    std::string m_literal;  /* +0x44 */
};


/* Folder one def file writes to. Original name unknown. */
struct targetDir_t
{
    targetDir_t();
    ~targetDir_t();

    std::string dir;        /* +0x00 */
    bool        assetDir;   /* +0x1c, #target_sub_asset_dir */
};

/* One parsed .gdf header, 0xa4 bytes. Original name unknown. */
struct defFile_t
{
    defFile_t();

    std::string                fileName;    /* +0x00 */
    std::string                name;        /* +0x1c */
    std::string                dll;         /* +0x38 */
    std::string                sourceDir;   /* +0x54 */
    std::string                fileExt;     /* +0x70 */
    bool                       hasFileExt;  /* +0x8c */
    int                        version;     /* +0x90 */
    std::vector< targetDir_t > targetDirs;  /* +0x94 */
};

typedef std::map< std::string, defFile_t * > defFileMap_t;

extern defFileMap_t g_defFiles;     /* 0x00465550 */

/* The folder every source folder lives in. */
extern std::string g_sourceDir;       /* 0x0044f2c4 */

/* The open file and the entry picked in it. */
extern std::string g_openFileName;  /* 0x0044e1f0 */
extern std::string g_newEntryName; /* 0x0044e20c */
extern std::string g_openEntryType; /* 0x0044e228 */

/* Called by GetGdtFiles for each file. Original name unknown. */
typedef void ( *gdtCallback_t )( std::string fileName );


bool        EmitDef( ValueData *data );
void        EmitParameterList( std::vector< Variable * > *variables, parseVal_t val, VariableScope *scope );
Variable   *GetVariable( parseVal_t val, VariableScope *scope );
parseVal_t *GetParseData( std::string fileName );
void        GetParseErrorLine( const char *text, const char *pos, int *line, std::string *lineText, std::string *marker );
void        GetGdtFiles( gdtCallback_t callback, int stageId );
float       GetFloat( parseVal_t val );
void        AddGdfEntries( std::string fileName, VariableScope *scope );
void        AddKeyList( std::string fileName );
void        LoadGdtFiles( void );                                  /* 0x0041c4d0, original name unknown */
std::string MakeRelativePath( std::string base, std::string path );

std::string Indent( int indent );
std::string EscapeString( std::string text );
void        EmitInfoList( Object *object, parseVal_t val, VariableScope *scope );

#endif
