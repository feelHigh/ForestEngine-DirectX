#include "pch.h"
#include "Component.h"


namespace forest
{
Component::Component(COMPONENT_TYPE _Type)
    : m_type(_Type)
    , m_owner(nullptr)
{
}

Component::Component(const Component& origin)
    : Entity(origin)
    , m_type(origin.m_type)
    , m_owner(nullptr)
{
}

Component::~Component()
{
}

} // namespace forest
