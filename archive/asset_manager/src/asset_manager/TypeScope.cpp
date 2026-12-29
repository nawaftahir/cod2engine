#include "TypeScope.h"
#include "ValueScope.h"


TypeScope::TypeScope( VariableList *scope )
{
    m_scope    = scope;
    m_hasValue = false;
}


Value *TypeScope::CreateDefaultValue( Variable *variable )
{
    return new ValueScope( variable, m_scope );
}
