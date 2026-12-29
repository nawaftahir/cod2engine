#include "ConstNull.h"
#include "TypeVoid.h"


void ConstNull::ValueUpdated( Variable *variable )
{
    Updated();
}


void ConstNull::Updated( void )
{
    m_value = 0;
    Variable::Updated();
}


ConstNull::ConstNull()
{
    m_name  = "NULL";
    m_type  = new TypeVoid;
    m_value = 0;

    Variable::Updated();
}
