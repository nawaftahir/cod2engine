#include "TypeScope.h"
#include "ValueScope.h"


TypeScope::TypeScope( VariableList *scope ) // original name unknown
{
    m_scope    = scope;
    m_hasValue = false;
}


Value *TypeScope::CreateDefaultValue( Variable *variable ) // original name unknown
{
    return new ValueScope( variable, m_scope );
}
