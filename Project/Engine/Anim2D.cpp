#include "pch.h"
#include "Anim2D.h"

#include "Animator2D.h"
#include "TimeMgr.h"

#include "Device.h"
#include "ConstBuffer.h"


namespace forest
{
Anim2D::Anim2D()
    : m_animator(nullptr)
    , m_vecFrm{}
    , m_curFrmIdx(0)
    , m_bFinish(false)
    , m_atlasTex(nullptr)
    , m_fAccTime(0.f)
    , m_bUseBackGround(false)
{
}

Anim2D::Anim2D(const Anim2D& origin)
    : Entity(origin)
    , m_animator(nullptr)
    , m_vecFrm(origin.m_vecFrm)
    , m_curFrmIdx(origin.m_curFrmIdx)
    , m_bFinish(origin.m_bFinish)
    , m_atlasTex(origin.m_atlasTex)
    , m_fAccTime(origin.m_fAccTime)
    , m_bUseBackGround(origin.m_bUseBackGround)
{
}

Anim2D::~Anim2D()
{
}

void Anim2D::finaltick()
{
    if (m_bFinish)
        return;

    float DeltaTime = m_animator->GetAnimatorUpdateMode() == AnimatorUpdateMode::Normal ? DT : DT_ENGINE;

    m_fAccTime += DeltaTime;

    if (m_vecFrm[m_curFrmIdx].Duration < m_fAccTime)
    {
        m_fAccTime -= m_vecFrm[m_curFrmIdx].Duration;
        ++m_curFrmIdx;
        if (m_vecFrm.size() <= m_curFrmIdx)
        {
            m_curFrmIdx = (int)m_vecFrm.size() - 1;
            m_bFinish = true;
        }
    }
}

void Anim2D::UpdateData()
{
    // upload current frame info to const buffer (b2)
    static ConstBuffer* pCB = Device::GetInst()->GetConstBuffer(CB_TYPE::ANIM2D_DATA);
    tAnimData2D data = {};
    data.UseAnim2D = 1;
    data.vLeftTop = m_vecFrm[m_curFrmIdx].vLeftTop;
    data.vSliceSize = m_vecFrm[m_curFrmIdx].vSlice;
    data.vBackGround = m_vecFrm[m_curFrmIdx].vBackground;
    data.vOffset = m_vecFrm[m_curFrmIdx].vOffset;
    data.UseBackGround = m_bUseBackGround;

    pCB->SetData(&data);
    pCB->UpdateData();

    // bind atlas texture to t12
    m_atlasTex->UpdateData(12);
}

void Anim2D::Clear()
{
    static ConstBuffer* pCB = Device::GetInst()->GetConstBuffer(CB_TYPE::ANIM2D_DATA);
    tAnimData2D data = {};
    data.UseAnim2D = 0;
    data.UseBackGround = 0;

    pCB->SetData(&data);
    pCB->UpdateData();
}

void Anim2D::Create(Animator2D* _Animator, Ptr<Texture> _Atlas, Vec2 _vLeftTop, Vec2 _vSliceSize, Vec2 _vOffset, Vec2 _vBackground, int _FrmCount,
                     float _FPS, bool _UseBackGround)
{
    m_animator = _Animator;
    m_atlasTex = _Atlas;
    m_bUseBackGround = _UseBackGround;

    Vec2 AtlasSize = Vec2((float)_Atlas->GetWidth(), (float)_Atlas->GetHeight());

    for (int i = 0; i < _FrmCount; ++i)
    {
        tAnim2DFrm frm = {};

        frm.vSlice = Vec2(_vSliceSize.x, _vSliceSize.y) / AtlasSize;

        frm.vLeftTop = Vec2(_vLeftTop.x, _vLeftTop.y) / AtlasSize;
        frm.vLeftTop.x += frm.vSlice.x * i;

        frm.vOffset = Vec2(_vOffset.x, _vOffset.y) / AtlasSize;
        frm.vBackground = Vec2(_vBackground.x, _vBackground.y) / AtlasSize;
        frm.Duration = 1.f / _FPS;

        m_vecFrm.push_back(frm);
    }
}

bool Anim2D::SaveAnim(const wstring& _FilePath)
{
    FILE* pFile = nullptr;

    _wfopen_s(&pFile, _FilePath.c_str(), L"w");

    if (nullptr == pFile)
    {
        LOG(Warning, "File Open Failed!");
        return false;
    }

    // animation name
    fwprintf_s(pFile, L"[ANIM_NAME]\n");

    wstring strName = GetName();
    fwprintf_s(pFile, strName.c_str());
    fwprintf_s(pFile, L"\n\n");

    // Atlas Texture
    fwprintf_s(pFile, L"[ATLAS_TEXTURE]\n");

    wstring strKey;
    wstring strRelativePath;

    if (nullptr != m_atlasTex.Get())
    {
        strKey = m_atlasTex->GetKey();
        strRelativePath = m_atlasTex->GetRelativePath();
    }

    fwprintf_s(pFile, strKey.c_str());
    fwprintf_s(pFile, L"\n");
    fwprintf_s(pFile, strRelativePath.c_str());
    fwprintf_s(pFile, L"\n\n");

    // frame data
    // frame count
    fwprintf_s(pFile, L"[FRAME_COUNT]\n");
    fwprintf_s(pFile, L"%d\n\n", (int)m_vecFrm.size());

    for (int i = 0; i < (int)m_vecFrm.size(); ++i)
    {
        fwprintf_s(pFile, L"[FRAME_INDEX]\n");
        fwprintf_s(pFile, L"%d\n", i);

        fwprintf_s(pFile, L"[LEFT_TOP]\n");
        fwprintf_s(pFile, L"%f %f\n", m_vecFrm[i].vLeftTop.x, m_vecFrm[i].vLeftTop.y);

        fwprintf_s(pFile, L"[SLICE_SIZE]\n");
        fwprintf_s(pFile, L"%f %f\n", m_vecFrm[i].vSlice.x, m_vecFrm[i].vSlice.y);

        fwprintf_s(pFile, L"[OFFSET]\n");
        fwprintf_s(pFile, L"%f %f\n", m_vecFrm[i].vOffset.x, m_vecFrm[i].vOffset.y);

        fwprintf_s(pFile, L"[BACKGROUND]\n");
        fwprintf_s(pFile, L"%f %f\n", m_vecFrm[i].vBackground.x, m_vecFrm[i].vBackground.y);

        fwprintf_s(pFile, L"[DURATION]\n");
        fwprintf_s(pFile, L"%f\n\n", m_vecFrm[i].Duration);
    }

    // Use BackGround
    fwprintf_s(pFile, L"[USE_BACKGROUND]\n");
    fwprintf_s(pFile, L"%s", m_bUseBackGround ? L"true" : L"false");

    fclose(pFile);

    return true;
}

bool Anim2D::LoadAnim(const wstring& _FilePath)
{
    FILE* pFile = nullptr;

    _wfopen_s(&pFile, _FilePath.c_str(), L"r");
    std::filesystem::path filePath = _FilePath;

    if (nullptr == pFile)
    {
        LOG(Warning, "File Open Failed!");
        return false;
    }

    if (L".anim" != filePath.extension())
    {
        LOG(Warning, "File Open Failed!");
        fclose(pFile);
        return false;
    }

    // load animation name
    while (true)
    {
        wchar_t szRead[256] = {};
        if (EOF == fwscanf_s(pFile, L"%s", szRead, 256))
        {
            break;
        }

        if (!wcscmp(szRead, L"[ANIM_NAME]"))
        {
            fwscanf_s(pFile, L"%s", szRead, 256);
            SetName(szRead);
        }
        else if (!wcscmp(szRead, L"[ATLAS_TEXTURE]"))
        {
            wstring strKey, strRelativePath;

            // read string including whitespace
            fgetws(szRead, sizeof(szRead), pFile); // strip '\n'
            fgetws(szRead, sizeof(szRead), pFile);
            strKey = szRead;
            strKey.erase(remove(strKey.begin(), strKey.end(), '\n'), strKey.end()); // strip '\n'

            fgetws(szRead, sizeof(szRead), pFile);
            strRelativePath = szRead;
            strRelativePath.erase(remove(strRelativePath.begin(), strRelativePath.end(), '\n'), strRelativePath.end()); // strip '\n'

            m_atlasTex = AssetMgr::GetInst()->Load<Texture>(strKey, strRelativePath);
        }
        else if (!wcscmp(szRead, L"[FRAME_COUNT]"))
        {
            int iFrameCount = 0;
            fwscanf_s(pFile, L"%d", &iFrameCount);
            m_vecFrm.resize(iFrameCount);

            int iCurFrame = 0;
            while (true)
            {
                fwscanf_s(pFile, L"%s", szRead, 256);

                if (!wcscmp(szRead, L"[FRAME_INDEX]"))
                {
                    fwscanf_s(pFile, L"%d", &iCurFrame);
                }
                else if (!wcscmp(szRead, L"[LEFT_TOP]"))
                {
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].vLeftTop.x);
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].vLeftTop.y);
                }
                else if (!wcscmp(szRead, L"[SLICE_SIZE]"))
                {
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].vSlice.x);
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].vSlice.y);
                }
                else if (!wcscmp(szRead, L"[OFFSET]"))
                {
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].vOffset.x);
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].vOffset.y);
                }
                else if (!wcscmp(szRead, L"[BACKGROUND]"))
                {
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].vBackground.x);
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].vBackground.y);
                }
                else if (!wcscmp(szRead, L"[DURATION]"))
                {
                    fwscanf_s(pFile, L"%f", &m_vecFrm[iCurFrame].Duration);
                }
                else if (!wcscmp(szRead, L"[USE_BACKGROUND]"))
                {
                    fwscanf_s(pFile, L"%s", szRead, 256);

                    if (!wcscmp(szRead, L"true"))
                        m_bUseBackGround = true;
                    else
                        m_bUseBackGround = false;

                    if (iFrameCount - 1 <= iCurFrame)
                        break;
                }
            }
        }
    }

    fclose(pFile);

    return true;
}

UINT Anim2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += SaveWStringToFile(GetName(), _File);

    size_t FrameCount = m_vecFrm.size();
    fwrite(&FrameCount, sizeof(size_t), 1, _File);
    fwrite(m_vecFrm.data(), sizeof(tAnim2DFrm), FrameCount, _File);

    fwrite(&m_bUseBackGround, sizeof(bool), 1, _File);

    MemoryByte += SaveAssetRef(m_atlasTex, _File);

    MemoryByte += sizeof(size_t);
    MemoryByte += UINT(sizeof(tAnim2DFrm) * FrameCount);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT Anim2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    wstring name;
    MemoryByte += LoadWStringFromFile(name, _File);
    SetName(name);

    size_t FrameCount = 0;
    fread(&FrameCount, sizeof(size_t), 1, _File);
    m_vecFrm.resize(FrameCount);
    fread(m_vecFrm.data(), sizeof(tAnim2DFrm), FrameCount, _File);

    fread(&m_bUseBackGround, sizeof(bool), 1, _File);

    MemoryByte += LoadAssetRef(m_atlasTex, _File);

    MemoryByte += sizeof(size_t);
    MemoryByte += UINT(sizeof(tAnim2DFrm) * FrameCount);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

} // namespace forest
