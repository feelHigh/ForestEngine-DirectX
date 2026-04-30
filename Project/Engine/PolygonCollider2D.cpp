#include "pch.h"
#include "PolygonCollider2D.h"

#include "components.h"
#include <box2d/b2_fixture.h>


namespace forest
{
PolygonCollider2D::PolygonCollider2D()
    : Collider2D(COMPONENT_TYPE::POLYGONCOLLIDER2D)
    , m_points{}
{
    // default shape: regular pentagon (CCW)
    m_points.resize(5);
    float fTheta = 0;
    for (UINT i = 0; i < 5; i++)
    {
        fTheta = (XM_2PI / 5) * i;
        m_points[i] = Vec2(cosf(fTheta), sinf(fTheta));
    }
}

PolygonCollider2D::~PolygonCollider2D()
{
}

void PolygonCollider2D::AddPoint(Vec2 _Point)
{
    m_points.push_back(_Point);
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void PolygonCollider2D::SetPoint(int _Idx, Vec2 _Point)
{
    if (_Idx >= m_points.size())
        return;

    m_points[_Idx] = _Point;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void PolygonCollider2D::PointReSize(int _size)
{
    if (_size < 0)
        _size = 0;

    // Box2D polygon vertex limit
    if (_size > 8)
        _size = 8;

    m_points.resize(_size);
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void PolygonCollider2D::begin()
{
    Collider2D::begin();
}

void PolygonCollider2D::finaltick()
{
    Collider2D::finaltick();

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    if (!m_points.empty())
    {
        Matrix matWorld = GetTransform()->GetWorldMat();
        Matrix matTranslation = XMMatrixTranslation(m_offset.x, m_offset.y, 0.0f);

        Vec3 color = m_collisionCount > 0 || m_triggerCount > 0 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f);

        GamePlayStatic::DrawDebugPolygon(matTranslation * matWorld, color, m_points, false);
    }
}

UINT PolygonCollider2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider2D::SaveToLevelFile(_File);
    int count = (int)m_points.size();
    fwrite(&count, sizeof(int), 1, _File);
    for (size_t i = 0; i < count; i++)
    {
        fwrite(&m_points[i], sizeof(Vec2), 1, _File);
    }

    MemoryByte += sizeof(int);
    MemoryByte += count * sizeof(Vec2);

    return MemoryByte;
}

UINT PolygonCollider2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider2D::LoadFromLevelFile(_File);
    int count = 0;
    fread(&count, sizeof(int), 1, _File);
    m_points.resize(count);
    for (size_t i = 0; i < count; i++)
    {
        fread(&m_points[i], sizeof(Vec2), 1, _File);
    }

    MemoryByte += sizeof(int);
    MemoryByte += count * sizeof(Vec2);

    return MemoryByte;
}

} // namespace forest
