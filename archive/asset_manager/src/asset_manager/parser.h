#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>

#include "parsetree.h"

class Object;
class ValueData;
class Variable;
class VariableList;

/* The folder that holds the source and target folders, and the game folder below it (-gamedir). */
extern std::string g_basedir;
extern std::string g_gamedir;

Variable    *GetVariable( sval_u val, VariableList *scope );
float        GetFloat( sval_u val );
void         EmitParameterList( std::vector< Variable * > *variables, sval_u val, VariableList *scope );
void         EmitObjectInfoList( Object *object, sval_u val, VariableList *scope );
bool         EmitDef( ValueData *data );
sval_u      *GetParseData( std::string fileName );
void         GetErrorLineInfo( const char *text, const char *pos, int *line, std::string *lineText, std::string *marker );
void         ProcessAllGdtDirs( void ( *callback )( std::string ), int stageId );
void         AddGdfEntries( std::string fileName, VariableList *scope );
void         AddKeyList( std::string fileName );
void         LoadGdtFiles( void );

#endif
