#ifndef CONVERTVALUE_H
#define CONVERTVALUE_H

/* What a converter dll sees of an asset. */
class ConvertValue
{
public:
    virtual const char    *GetName( void ) = 0;
    virtual int            GetVerbose( void ) = 0;
    virtual const char    *GetSourceDirectory( void ) = 0;
    virtual const char    *GetTargetDirectory( unsigned int index ) = 0;
    virtual const char    *GetRelativeTargetDirectory( unsigned int index ) = 0;
    virtual const char    *GetSourceRootDirectory( void ) = 0;
    virtual const char    *GetTargetRootDirectory( void ) = 0;
    virtual const char    *GetNextKey( const char *name ) = 0;
    virtual ConvertValue  *GetValue( const char *name ) = 0;
    virtual bool           IsPrimType( void ) = 0;
    virtual const char    *GetString( void ) = 0;
    virtual int            GetInteger( void ) = 0;
    virtual float          GetFloat( void ) = 0;
    virtual void           AddTargetFile( const char *fileName ) = 0;
    virtual void           AddSourceFile( const char *fileName ) = 0;
    virtual int            GetPrimType( void ) = 0;    /* 1: integer, 2: float, 0: any other */
    virtual const char    *GetTargetPlatformRootDirectory( void ) = 0;
    virtual void           AddDebugFile( const char *fileName ) = 0;
    virtual int            GetPlatform( void ) = 0;
};

/* The "Convert" export of a converter dll. */
typedef int ( *ConvertFunc )( ConvertValue *data );

#endif
