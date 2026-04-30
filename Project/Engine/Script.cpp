#include "pch.h"
#include "Script.h"


namespace forest
{
Script::Script(UINT _ScriptType)
    : Component(COMPONENT_TYPE::SCRIPT)
    , m_scriptType(_ScriptType)
    , m_vecParam{}
{
}

Script::Script(const Script& origin)
    : Component(origin)
    , m_scriptType(origin.m_scriptType)
    , m_vecParam{}
{
}

Script::~Script()
{
}

} // namespace forest
