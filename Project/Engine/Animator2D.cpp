#include "pch.h"
#include "Animator2D.h"

#include "Anim2D.h"
#include "PathMgr.h"


namespace forest
{
Animator2D::Animator2D()
    : Component(COMPONENT_TYPE::ANIMATOR2D)
    , m_updateMode(AnimatorUpdateMode::Normal)
    , m_mapAnim{}
    , m_curAnim(nullptr)
    , m_bRepeat(false)
{
}

Animator2D::Animator2D(const Animator2D& origin)
    : Component(origin)
    , m_updateMode(origin.m_updateMode)
    , m_mapAnim{}
    , m_curAnim(nullptr)
    , m_bRepeat(origin.m_bRepeat)
{
    map<wstring, Anim2D*>::const_iterator iter = origin.m_mapAnim.begin();
    for (; iter != origin.m_mapAnim.end(); ++iter)
    {
        Anim2D* pCloneAnim = iter->second->Clone();

        pCloneAnim->m_animator = this;
        m_mapAnim.insert(make_pair(iter->first, pCloneAnim));
    }

    if (nullptr != origin.m_curAnim)
    {
        m_curAnim = FindAnim(origin.m_curAnim->GetName());
    }
}

Animator2D::~Animator2D()
{
    Delete_Map(m_mapAnim);
}

void Animator2D::finaltick()
{
    if (nullptr == m_curAnim)
        return;

    if (m_curAnim->IsFinish() && m_bRepeat)
    {
        m_curAnim->Reset();
    }

    m_curAnim->finaltick();
}

void Animator2D::UpdateData()
{
    if (nullptr == m_curAnim)
        return;

    m_curAnim->UpdateData();
}

void Animator2D::Clear()
{
    Anim2D::Clear();
}

void Animator2D::Create(const wstring& _strKey, Ptr<Texture> _AltasTex, Vec2 _LeftTop, Vec2 _vSliceSize, Vec2 _OffsetPos, Vec2 _Background,
                         int _FrmCount, float _FPS, bool _UseBackGround)
{
    Anim2D* pAnim = FindAnim(_strKey);
    if (nullptr != pAnim)
    {
        assert(nullptr);
        return;
    }

    pAnim = new Anim2D;
    pAnim->SetName(_strKey);
    pAnim->Create(this, _AltasTex, _LeftTop, _vSliceSize, _OffsetPos, _Background, _FrmCount, _FPS, _UseBackGround);
    m_mapAnim.insert(make_pair(_strKey, pAnim));
}

Anim2D* Animator2D::FindAnim(const wstring& _strKey)
{
    map<wstring, Anim2D*>::iterator iter = m_mapAnim.find(_strKey);

    if (iter == m_mapAnim.end())
        return nullptr;

    return iter->second;
}

bool Animator2D::DeleteAnim(const wstring& _strAnimName)
{
    Anim2D* deleteAnim = FindAnim(_strAnimName);
    if (nullptr == deleteAnim)
        return false;

    m_mapAnim.erase(_strAnimName);

    if (deleteAnim == m_curAnim)
        m_curAnim = nullptr;

    delete deleteAnim;
    deleteAnim = nullptr;

    return true;
}

void Animator2D::Play(const wstring& _strAnimName, bool _bRepeat)
{
    Anim2D* pAnim = FindAnim(_strAnimName);
    if (nullptr == pAnim)
        return;

    m_bRepeat = _bRepeat;
    m_curAnim = pAnim;
    m_curAnim->Reset();
}

bool Animator2D::IsFinish() const
{
    if (nullptr == m_curAnim)
        return false;

    return m_curAnim->IsFinish();
}

UINT Animator2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_updateMode, sizeof(AnimatorUpdateMode), 1, _File);

    size_t AnimCount = m_mapAnim.size();
    fwrite(&AnimCount, sizeof(size_t), 1, _File);

    for (const auto& pair : m_mapAnim)
    {
        MemoryByte += pair.second->SaveToLevelFile(_File);
    }

    wstring strCurAnimName;
    if (nullptr != m_curAnim)
    {
        strCurAnimName = m_curAnim->GetName();
    }
    MemoryByte += SaveWStringToFile(strCurAnimName, _File);

    fwrite(&m_bRepeat, sizeof(bool), 1, _File);

    MemoryByte += sizeof(AnimatorUpdateMode);
    MemoryByte += sizeof(size_t);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT Animator2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_updateMode, sizeof(AnimatorUpdateMode), 1, _File);

    size_t AnimCount = 0;
    fread(&AnimCount, sizeof(size_t), 1, _File);

    for (size_t i = 0; i < AnimCount; ++i)
    {
        Anim2D* pNewAnim = new Anim2D;
        MemoryByte += pNewAnim->LoadFromLevelFile(_File);

        m_mapAnim.insert(make_pair(pNewAnim->GetName(), pNewAnim));
        pNewAnim->m_animator = this;
    }

    wstring strCurAnimName;
    MemoryByte += LoadWStringFromFile(strCurAnimName, _File);

    m_curAnim = FindAnim(strCurAnimName);

    fread(&m_bRepeat, sizeof(bool), 1, _File);

    MemoryByte += sizeof(AnimatorUpdateMode);
    MemoryByte += sizeof(size_t);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

void Animator2D::SaveAnimations(const wstring& _strRelativePath)
{
    wstring strFolderPath = PathMgr::GetContentPath();
    strFolderPath += _strRelativePath;

    for (const auto& pair : m_mapAnim)
    {
        wstring strFilePath = strFolderPath + L"/" + pair.first + L".anim";
        if (!pair.second->SaveAnim(strFilePath))
        {
            LOG(Warning, "Animation Save Failed!");
        }
    }
}

void Animator2D::LoadAnimation(const wstring& _strRelativePath)
{
    wstring strFilePath = PathMgr::GetContentPath();
    strFilePath += _strRelativePath;

    Anim2D* pNewAnim = new Anim2D;

    if (!pNewAnim->LoadAnim(strFilePath))
    {
        LOG(Warning, "Animation Load Failed!");
        delete pNewAnim;
        return;
    }

    // reload if already present
    if (FindAnim(pNewAnim->GetName()))
    {
        LOG(Warning, "Animation Already Exists Animation Reloaded!");
        DeleteAnim(pNewAnim->GetName()); // remove existing instance
    }

    pNewAnim->m_animator = this;
    m_mapAnim.insert(make_pair(pNewAnim->GetName(), pNewAnim));
}

} // namespace forest
