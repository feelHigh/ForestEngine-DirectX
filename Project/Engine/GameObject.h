#pragma once

#include "Entity.h"


namespace forest
{
#define GET_COMPONENT(Type, TYPE)                                                                                                                    \
    class Type* Get##Type()                                                                                                                          \
    {                                                                                                                                                \
        return (class Type*)m_arrCom[(UINT)COMPONENT_TYPE::##TYPE];                                                                                  \
    }

class Component;
class RenderComponent;

class GameObject : public Entity
{
private:
    Component* m_arrCom[(UINT)COMPONENT_TYPE::END];
    RenderComponent* m_renderCom;

    vector<Script*> m_vecScript;
    vector<GameObject*> m_vecChild;

    GameObject* m_parent;

    int m_iLayerIdx; // index of the layer this object belongs to

    bool m_bActive;
    bool m_bDead;
    bool m_bBeginCalled;

    // Bone Socket
    tBoneSocket* m_boneSocket; // socket on the parent's skeletal mesh this object is attached to

public:
    virtual void begin();
    virtual void tick();
    virtual void finaltick();
    void render();
    void render(Ptr<Material> _mtrl);

public:
    void AddComponent(Component* _Component);
    void RemoveComponent(COMPONENT_TYPE _Type);
    void RemoveScript(Script* _script);
    Component* GetComponent(COMPONENT_TYPE _Type) const { return m_arrCom[(UINT)_Type]; }

    template <std::derived_from<Component> T>
    T* GetComponent()
    {
        for (UINT i = 0; i < (UINT)COMPONENT_TYPE::END; i++)
        {
            if (dynamic_cast<T*>(m_arrCom[i]))
                return (T*)m_arrCom[i];
        }
        return nullptr;
    }

    GET_COMPONENT(Transform, TRANSFORM);
    GET_COMPONENT(Animator2D, ANIMATOR2D);
    GET_COMPONENT(Animator, ANIMATOR);
    GET_COMPONENT(Light2D, LIGHT2D);
    GET_COMPONENT(Light, LIGHT);
    GET_COMPONENT(Camera, CAMERA);
    GET_COMPONENT(Rigidbody2D, RIGIDBODY2D);
    GET_COMPONENT(BoxCollider2D, BOXCOLLIDER2D);
    GET_COMPONENT(CircleCollider2D, CIRCLECOLLIDER2D);
    GET_COMPONENT(PolygonCollider2D, POLYGONCOLLIDER2D);
    GET_COMPONENT(EdgeCollider2D, EDGECOLLIDER2D);
    GET_COMPONENT(Rigidbody, RIGIDBODY);
    GET_COMPONENT(BoxCollider, BOXCOLLIDER);
    GET_COMPONENT(SphereCollider, SPHERECOLLIDER);
    GET_COMPONENT(CapsuleCollider, CAPSULECOLLIDER);
    GET_COMPONENT(MeshCollider, MESHCOLLIDER);
    GET_COMPONENT(CharacterController, CHARACTERCONTROLLER);
    GET_COMPONENT(SoundListener, SOUNDLISTENER);
    GET_COMPONENT(MeshRender, MESHRENDER);
    GET_COMPONENT(TileMap, TILEMAP);
    GET_COMPONENT(ParticleSystem, PARTICLESYSTEM);
    GET_COMPONENT(SkyBox, SKYBOX);
    GET_COMPONENT(Decal, DECAL);
    GET_COMPONENT(LandScape, LANDSCAPE);
    GET_COMPONENT(TextRender, TEXTRENDER);

    GameObject* GetParent() const { return m_parent; }
    const vector<Script*>& GetScripts() const { return m_vecScript; }
    RenderComponent* GetRenderComponent() const { return m_renderCom; }

    template <std::derived_from<Script> T>
    T* GetScript()
    {
        for (size_t i = 0; i < m_vecScript.size(); ++i)
        {
            if (dynamic_cast<T*>(m_vecScript[i]))
                return (T*)m_vecScript[i];
        }
        return nullptr;
    }

    void DisconnectWithParent();
    void DisconnectWithLayer();

    void AddChild(GameObject* _Child);

    bool IsActive() const;
    void SetActive(bool _bActive);

    bool IsDead() const { return m_bDead; }

    bool IsAncestor(GameObject* _Other);

public:
    const vector<GameObject*>& GetChildObject() const { return m_vecChild; }
    GameObject* GetChildObject(const wstring& _Name) const;

    int GetLayerIdx() const { return m_iLayerIdx; }

public:
    const tBoneSocket* GetBoneSocket() const { return m_boneSocket; }
    void SetBoneSocket(tBoneSocket* _BoneSocket) { m_boneSocket = _BoneSocket; }
    void DetachBoneSockets();

    CLONE(GameObject);

public:
    GameObject();
    GameObject(const GameObject& origin);
    virtual ~GameObject();

    friend class GameObjectEx;
    friend class Layer;
    friend class TaskMgr;
    friend class LevelSaveLoad;
};

} // namespace forest
