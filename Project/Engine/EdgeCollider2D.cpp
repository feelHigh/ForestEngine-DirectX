#include "pch.h"
#include "EdgeCollider2D.h"

#include "components.h"


namespace forest
{
EdgeCollider2D::EdgeCollider2D()
    : Collider2D(COMPONENT_TYPE::EDGECOLLIDER2D)
    , m_edgeRadius(0.f)
    , m_startPoint(Vec2())
    , m_endPoint(Vec2())
    , m_bUseAdjacentStartPoint(false)
    , m_bUseAdjacentEndPoint(false)
    , m_adjacentStartPoint(Vec2())
    , m_adjacentEndPoint(Vec2())
{
}

EdgeCollider2D::~EdgeCollider2D()
{
}

void EdgeCollider2D::begin()
{
    Collider2D::begin();
}

void EdgeCollider2D::finaltick()
{
    Collider2D::finaltick();

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    Vec3 color = m_collisionCount > 0 || m_triggerCount > 0 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f);
    Matrix matWorld = GetTransform()->GetWorldMat();
    Vec3 WorldScale = GetTransform()->GetWorldScale();
    Matrix matInvScale = XMMatrixScaling(1.f / WorldScale.x, 1.f / WorldScale.y, 1.f / WorldScale.z);

    Vec3 StartPoint = Vec3(m_startPoint.x + m_offset.x, m_startPoint.y + m_offset.y, 0.f);
    Vec3 EndPoint = Vec3(m_endPoint.x + m_offset.x, m_endPoint.y + m_offset.y, 0.f);

    StartPoint *= WorldScale;
    EndPoint *= WorldScale;

    GamePlayStatic::DrawDebugLine(matInvScale * matWorld, StartPoint, EndPoint, color, false);

    if (m_bUseAdjacentStartPoint)
    {
        Vec3 AdjacentStartPoint = Vec3(m_adjacentStartPoint.x + m_offset.x, m_adjacentStartPoint.y + m_offset.y, 0.f);
        AdjacentStartPoint *= WorldScale;
        GamePlayStatic::DrawDebugLine(matInvScale * matWorld, StartPoint, AdjacentStartPoint, Vec3(0.f, 0.63f, 0.909f), false);
    }

    if (m_bUseAdjacentEndPoint)
    {
        Vec3 AdjacentEndPoint = Vec3(m_adjacentEndPoint.x + m_offset.x, m_adjacentEndPoint.y + m_offset.y, 0.f);
        AdjacentEndPoint *= WorldScale;
        GamePlayStatic::DrawDebugLine(matInvScale * matWorld, EndPoint, AdjacentEndPoint, Vec3(0.f, 0.63f, 0.909f), false);
    }
}

void EdgeCollider2D::SetEdgeRadius(float _Radius)
{
    if (m_edgeRadius == _Radius)
        return;

    m_edgeRadius = _Radius;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void EdgeCollider2D::SetStartPoint(Vec2 _Point)
{
    if (m_startPoint == _Point)
        return;

    m_startPoint = _Point;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void EdgeCollider2D::SetEndPoint(Vec2 _Point)
{
    if (m_endPoint == _Point)
        return;

    m_endPoint = _Point;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void EdgeCollider2D::SetUseAdjacentStartPoint(bool _Use)
{
    if (m_bUseAdjacentStartPoint == _Use)
        return;

    m_bUseAdjacentStartPoint = _Use;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void EdgeCollider2D::SetUseAdjacentEndPoint(bool _Use)
{
    if (m_bUseAdjacentEndPoint == _Use)
        return;

    m_bUseAdjacentEndPoint = _Use;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void EdgeCollider2D::SetAdjacentStartPoint(Vec2 _Point)
{
    if (m_adjacentStartPoint == _Point)
        return;

    m_adjacentStartPoint = _Point;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void EdgeCollider2D::SetAdjacentEndPoint(Vec2 _Point)
{
    if (m_adjacentEndPoint == _Point)
        return;

    m_adjacentEndPoint = _Point;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

UINT EdgeCollider2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider2D::SaveToLevelFile(_File);
    fwrite(&m_edgeRadius, sizeof(float), 1, _File);
    fwrite(&m_startPoint, sizeof(Vec2), 1, _File);
    fwrite(&m_endPoint, sizeof(Vec2), 1, _File);
    fwrite(&m_bUseAdjacentStartPoint, sizeof(bool), 1, _File);
    fwrite(&m_bUseAdjacentEndPoint, sizeof(bool), 1, _File);
    fwrite(&m_adjacentEndPoint, sizeof(Vec2), 1, _File);
    fwrite(&m_bUseAdjacentEndPoint, sizeof(Vec2), 1, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(Vec2);

    return MemoryByte;
}

UINT EdgeCollider2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider2D::LoadFromLevelFile(_File);
    fread(&m_edgeRadius, sizeof(float), 1, _File);
    fread(&m_startPoint, sizeof(Vec2), 1, _File);
    fread(&m_endPoint, sizeof(Vec2), 1, _File);
    fread(&m_bUseAdjacentStartPoint, sizeof(bool), 1, _File);
    fread(&m_bUseAdjacentEndPoint, sizeof(bool), 1, _File);
    fread(&m_adjacentEndPoint, sizeof(Vec2), 1, _File);
    fread(&m_bUseAdjacentEndPoint, sizeof(Vec2), 1, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(Vec2);

    return MemoryByte;
}

} // namespace forest
