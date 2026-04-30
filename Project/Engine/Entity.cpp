#include "pch.h"
#include "Entity.h"


namespace forest
{
UINT Entity::g_NextID = 0;

Entity::Entity()
    : m_iD(g_NextID++)
{
}

Entity::Entity(const Entity& origin)
    : m_iD(g_NextID++)
    , m_strName(origin.m_strName)
{
}

Entity::~Entity()
{
}

} // namespace forest
