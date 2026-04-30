#pragma once
#include "Entity.h"

#include "Texture.h"


namespace forest
{
struct tAnim2DFrm
{
    Vec2 vLeftTop;
    Vec2 vSlice;
    Vec2 vOffset;
    Vec2 vBackground;
    float Duration;
};

class Animator2D;

class Anim2D : public Entity
{
private:
    Animator2D* m_animator;

    vector<tAnim2DFrm> m_vecFrm;
    int m_curFrmIdx;
    bool m_bFinish;

    Ptr<Texture> m_atlasTex;

    float m_fAccTime;

    bool m_bUseBackGround;

public:
    void finaltick();
    void UpdateData();
    bool IsFinish() const { return m_bFinish; }
    void Reset()
    {
        m_bFinish = false;
        m_curFrmIdx = 0;
        m_fAccTime = 0.f;
    }
    static void Clear();
    void Create(Animator2D* _Animator, Ptr<Texture> _Atlas, Vec2 _vLeftTop, Vec2 _vSliceSize, Vec2 _vOffset, Vec2 _vBackground, int _FrmCount,
                float _FPS, bool _UseBackGround);

public:
    Ptr<Texture> GetAtlasTex() const { return m_atlasTex; }
    const vector<tAnim2DFrm>& GetVecFrm() const { return m_vecFrm; }
    int GetCurFrmIdx() const { return m_curFrmIdx; }
    bool IsUseBackGround() const { return m_bUseBackGround; }

public:
    bool SaveAnim(const wstring& _FilePath);
    bool LoadAnim(const wstring& _FilePath);

    UINT SaveToLevelFile(FILE* _File);
    UINT LoadFromLevelFile(FILE* _File);

    CLONE(Anim2D);

public:
    Anim2D();
    Anim2D(const Anim2D& origin);
    virtual ~Anim2D();

    friend class Animator2D;
    friend class SpriteEditor;
    friend class Outliner;
};

} // namespace forest
