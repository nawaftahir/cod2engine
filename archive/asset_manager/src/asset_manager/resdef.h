#ifndef RESDEF_H
#define RESDEF_H

#include <string>

#include "parsetree.h"

class Component;
class DataView;
class ListBox;
class ValueData;
class ValueMap;
class Variable;
class VariableList;

/* The open file: its data, its dialog and the map it is saved from. Class name from "currentGuiContext". */
class GuiContext
{
public:
    ~GuiContext();
    GuiContext();

    int          m_fileTime;    /* write time when it was opened */
    std::string  m_name;
    ValueData   *m_data;        /* name from the asserts */
    Variable    *m_archive;
    DataView    *m_view;
};

extern GuiContext  *currentGuiContext;
extern ValueMap    *g_defFileMap;

/* The open file and the entry picked in it. */
extern std::string  g_openFileName;
extern std::string  g_newEntryName;
extern std::string  g_openEntryType;

void         SetDataVariables( ListBox *listBox, sval_u iterExpr, sval_u iterVar, VariableList *scope );

/* Original names unknown. */
Component   *CreateDataComponent( ValueData *data );
void         SetDataComponent( Component *component, ValueData *data );
int __stdcall ListBoxSelectString( HWND hwnd, const char *text );
void         GetNewEntryName( std::string &name );
void         GetGuiFileName( std::string &name );
void         GetCurrentTypeName( std::string &name );
std::string  GetDefFileName( std::string name );
void         SaveGuiContext( std::string name );
void         SetGuiContext( GuiContext *context );
void         OpenGuiContext( std::string name );
void         NewGuiContext( void );

#endif
