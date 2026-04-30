#pragma once


namespace forest
{
class Entity
{
private:
    static UINT g_NextID;

private:
    const UINT m_iD;
    wstring m_strName;

public:
    void SetName(const wstring& _strName) { m_strName = _strName; }
    const wstring& GetName() const { return m_strName; }
    UINT GetID() const { return m_iD; }

public:
    virtual Entity* Clone() = 0;

public:
    Entity();
    Entity(const Entity& origin);
    virtual ~Entity();
};

} // namespace forest
