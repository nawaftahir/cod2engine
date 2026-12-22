/* Original file name unknown, it sorts between Component.cpp and DataView.cpp. The NULL of a resdef expression. */

#include "parser.h"


/* 0x00406350, original name unknown */
void VariableNull::OnChange( Variable *variable )
{
    SetModified();
}


/* 0x00406360 */
void VariableNull::SetModified( void )
{
    m_value = 0;
    Variable::SetModified();
}


/* 0x00406370 */
VariableNull::VariableNull()
{
    m_name  = "NULL";
    m_type  = new TypeVoid;
    m_value = 0;

    Variable::SetModified();
}
