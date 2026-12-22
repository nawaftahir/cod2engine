/* Original: e:\trees\asset_manager\asset_manager\MultiFileEdit.h (name from .\MultiFileEdit.cpp) */

#ifndef MULTIFILEEDIT_H
#define MULTIFILEEDIT_H

#include "Component.h"

#define MAX_MULTIFILEEDIT                1000
#define IDC_MULTIFILEEDIT_START          8000
#define IDC_MULTIFILEEDIT_END            8999
#define IDC_MULTIFILEEDIT_BUTTON_START   9000
#define IDC_MULTIFILEEDIT_BUTTON_END     9999

class MultiFileEdit : public LabelComponent
{
public:
    MultiFileEdit();
    virtual void  HandleEvent( Command *command );
    virtual ~MultiFileEdit();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Changed( void );
    void        Browse( void );
    static void Changed( int i );
    static void Browse( int i );
    static void Init( void );

    static MultiFileEdit *list[MAX_MULTIFILEEDIT];    /* 0x0044e288 */
    static bool updating;                   /* 0x0044f228 */

    std::string  m_lastFile;                /* +0x8c */
    CStatic     *m_pStatic;                 /* +0xa8 */
    CButton     *m_pButton;                 /* +0xac */
    CEdit       *m_pEdit;                   /* +0xb0 */
    int          m_iIndex;                  /* +0xb4 */
    std::string  m_relDir;                  /* +0xb8 */
};

#endif
