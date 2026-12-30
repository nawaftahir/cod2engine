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
    virtual void  ProcessEvent( Command *command );
    virtual ~FileEdit();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Changed( void );
    void        Browse( void );
    static void Changed( int i );
    static void Browse( int i );
    static void Init( void );

    static FileEdit *list[MAX_FILEEDIT];
    static bool updating;

    std::string  m_lastFile;
    CStatic     *m_pStatic;
    CButton     *m_pButton;
    CEdit       *m_pEdit;
    int          m_iIndex;
    std::string  m_relDir;
};

#endif
