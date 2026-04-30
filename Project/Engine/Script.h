#pragma once
#include "Component.h"

#include "TimeMgr.h"
#include "KeyMgr.h"
#include "GameObject.h"
#include "components.h"
#include "PhysicsMgr.h"


namespace forest
{
enum class SCRIPT_PARAM
{
    BOOL,
    INT,
    FLOAT,
    VEC2,
    VEC3,
    VEC4,
    OBJECT,
    STRING,
};

struct tScriptParam
{
    SCRIPT_PARAM eParam;
    void* pData;
    string strDesc;
    float DragSpeed;
};

class Script : public Component
{
private:
    const UINT m_scriptType;
    vector<tScriptParam> m_vecParam;

public:
    UINT GetScriptType() const { return m_scriptType; }
    const vector<tScriptParam>& GetScritpParam() { return m_vecParam; }

protected:
    void AddScriptParam(SCRIPT_PARAM eParam, void* _pData, const string& _Desc, float DragSpeed = 1.f)
    {
        m_vecParam.push_back(tScriptParam{eParam, _pData, _Desc, DragSpeed});
    }

public:
    virtual void finaltick() final {}

private:
    virtual void OnCollisionEnter(Collider2D* _OtherCollider){};
    virtual void OnCollisionStay(Collider2D* _OtherCollider){};
    virtual void OnCollisionExit(Collider2D* _OtherCollider){};

    virtual void OnTriggerEnter(Collider2D* _OtherCollider){};
    virtual void OnTriggerStay(Collider2D* _OtherCollider){};
    virtual void OnTriggerExit(Collider2D* _OtherCollider){};

private:
    virtual void OnCollisionEnter(Collider* _OtherCollider){};
    virtual void OnCollisionStay(Collider* _OtherCollider){};
    virtual void OnCollisionExit(Collider* _OtherCollider){};

    virtual void OnTriggerEnter(Collider* _OtherCollider){};
    virtual void OnTriggerStay(Collider* _OtherCollider){};
    virtual void OnTriggerExit(Collider* _OtherCollider){};

    virtual void OnControllerColliderHit(struct ControllerColliderHit Hit){};

public:
    virtual UINT SaveToLevelFile(FILE* _File) override = 0;
    virtual UINT LoadFromLevelFile(FILE* _File) override = 0;

    virtual Script* Clone() = 0;

public:
    Script(UINT _ScriptType);
    Script(const Script& origin);
    virtual ~Script();

    friend class Collider2D;
    friend class Collider;
    friend class CharacterController;
};

} // namespace forest
