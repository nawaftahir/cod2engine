/* Original: e:\trees\asset_manager\asset_manager\TypeScope.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x004241c0 */
TypeScope::TypeScope( VariableScope *scope )
{
    m_scope    = scope;
    m_hasValue = false;
}


/* 0x004241e0 */
Value *TypeScope::CreateDefaultValue( Variable *variable )
{
    return new ValueScope( variable, m_scope );
}
