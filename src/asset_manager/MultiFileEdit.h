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
    virtual void  ProcessEvent( Command *command );
    virtual ~MultiFileEdit();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Changed( void );
    void        Browse( void );
    static void Changed( int i );
    static void Browse( int i );
    static void Init( void );

    static MultiFileEdit *list[MAX_MULTIFILEEDIT];
    static bool updating;

    std::string  m_lastFile;
    CStatic     *m_pStatic;
    CButton     *m_pButton;
    CEdit       *m_pEdit;
    int          m_iIndex;
    std::string  m_relDir;
};

#endif
