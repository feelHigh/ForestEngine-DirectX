#include "pch.h"
#include "GrabageCollector.h"
#include "TimeMgr.h"

#include "Entity.h"


namespace forest
{
GrabageCollector::GrabageCollector()
    : m_vecEntity{}
    , m_accTime(0.f)
{
}

GrabageCollector::~GrabageCollector()
{
    Clear();
}

void GrabageCollector::tick()
{
    m_accTime += DT;

    if (m_accTime > 60.f)
    {
        Clear();
        m_accTime = 0.f;
    }
}

void GrabageCollector::Clear()
{
    Delete_Vec(m_vecEntity);
}

} // namespace forest
