#include "ConstNull.h"
#include "TypeVoid.h"


void ConstNull::ValueUpdated( Variable *variable ) // original name unknown
{
    Updated();
}


void ConstNull::Updated( void ) // original name unknown
{
    m_value = 0;
    Variable::Updated();
}


ConstNull::ConstNull() // original name unknown
{
    m_name  = "NULL";
    m_type  = new TypeVoid;
    m_value = 0;

    Variable::Updated();
}
