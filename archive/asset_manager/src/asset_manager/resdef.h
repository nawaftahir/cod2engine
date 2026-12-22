/* Original: e:\trees\asset_manager\asset_manager\resdef.h (name from .\resdef.cpp) */

#ifndef RESDEF_H
#define RESDEF_H

#include "parser.h"

class Component;
class DataView;
class ListBox;

/* The open file: its data, its dialog and the map it is saved from. Class name from "currentGuiContext". */
class GuiContext
{
public:
    ~GuiContext();
    GuiContext();

    int          m_fileTime;                /* +0x00, write time when it was opened */
    std::string  m_name;                    /* +0x04 */
    ValueData   *m_data;                    /* +0x20, name from the asserts */
    Variable    *m_archive;                 /* +0x24 */
    DataView    *m_view;                    /* +0x28 */
};

extern GuiContext *currentGuiContext;       /* 0x00462568 */

void       SetDataVariables( ListBox *listBox, parseVal_t iterExpr, parseVal_t iterVar, VariableScope *scope );
Component *CreateDataComponent( ValueData *data );                         /* 0x0041f5c0, original name unknown */
void       SetDataComponent( Component *component, ValueData *data );      /* 0x0041e8f0, original name unknown */

/* Original names unknown. */
int __stdcall ListBoxSelectString( HWND hwnd, const char *text );          /* 0x0041e9c0 */
void        GetNewEntryName( std::string &name );                          /* 0x0041ea20 */
void        GetGuiFileName( std::string &name );                          /* 0x0041ea80 */
void        GetCurrentTypeName( std::string &name );                       /* 0x0041eaf0 */
std::string GetDefFileName( std::string name );                            /* 0x00420320 */
void        SaveGuiContext( std::string name );                            /* 0x0041f2c0 */
void        SetGuiContext( GuiContext *context );                          /* 0x00420b50 */
void        OpenGuiContext( std::string name );                            /* 0x00420c60 */
void        NewGuiContext( void );                                         /* 0x00420fb0 */

#endif
