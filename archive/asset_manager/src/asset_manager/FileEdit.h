/* Original: e:\trees\asset_manager\asset_manager\FileEdit.h (name from .\FileEdit.cpp) */

#ifndef FILEEDIT_H
#define FILEEDIT_H

#include "Component.h"

#define MAX_FILEEDIT                1000
#define IDC_FILEEDIT_START          6000
#define IDC_FILEEDIT_END            6999
#define IDC_FILEEDIT_BUTTON_START   7000
#define IDC_FILEEDIT_BUTTON_END     7999

class FileEdit : public LabelComponent
{
public:
    FileEdit();
    virtual void  HandleEvent( Command *command );
    virtual ~FileEdit();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Changed( void );
    void        Browse( void );
    static void Changed( int i );
    static void Browse( int i );
    static void Init( void );

    static FileEdit *list[MAX_FILEEDIT];    /* 0x0044af90 */
    static bool updating;                   /* 0x0044bf30 */

    std::string  m_lastFile;                /* +0x8c */
    CStatic     *m_pStatic;                 /* +0xa8 */
    CButton     *m_pButton;                 /* +0xac */
    CEdit       *m_pEdit;                   /* +0xb0 */
    int          m_iIndex;                  /* +0xb4 */
    std::string  m_relDir;                  /* +0xb8 */
};

#endif
