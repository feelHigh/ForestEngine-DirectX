#pragma once
#include "Component.h"

#include "Texture.h"


namespace forest
{
class Anim2D;

class Animator2D : public Component
{
private:
    AnimatorUpdateMode m_updateMode;

    map<wstring, Anim2D*> m_mapAnim;
    Anim2D* m_curAnim;
    bool m_bRepeat;

public:
    virtual void finaltick() override;

    void UpdateData();
    static void Clear();

    // _LeftTop, _SliceSize, _Offset : Pixel Unit
    void Create(const wstring& _strKey, Ptr<Texture> _AltasTex, Vec2 _LeftTop, Vec2 _vSliceSize, Vec2 _OffsetPos, Vec2 _Background, int _FrmCount,
                float _FPS, bool _UseBackGround = false);

    Anim2D* FindAnim(const wstring& _strAnimName);
    void Play(const wstring& _strAnimName, bool _bRepeat = true);
    bool IsFinish() const;

private:
    bool DeleteAnim(const wstring& _strAnimName);

public:
    AnimatorUpdateMode GetAnimatorUpdateMode() const { return m_updateMode; }
    void SetAnimatorUpdateMode(AnimatorUpdateMode _Mode) { m_updateMode = _Mode; }

    const map<wstring, Anim2D*>& GetmapAnim() const { return m_mapAnim; }
    Anim2D* GetCurAnim() const { return m_curAnim; }

public:
    void SaveAnimations(const wstring& _strRelativePath);
    void LoadAnimation(const wstring& _strRelativePath);

    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Animator2D);

public:
    Animator2D();
    Animator2D(const Animator2D& origin);
    virtual ~Animator2D();

    friend class Outliner;
};

} // namespace forest
