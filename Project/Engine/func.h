#pragma once

namespace forest
{
class GameObject;
class Level;
class Script;
class Prefab;
template <typename T>
class Ptr;
class Asset;

namespace GamePlayStatic
{
    void SpawnGameObject(GameObject* _Target, int _LayerIdx);
    void DetachObject(GameObject* _Target);
    void AddChildObject(GameObject* _ParentObject, GameObject* _ChildObject);
    void AddChildObject(GameObject* _ParentObject, GameObject* _ChildObject, tBoneSocket* _BoneSocket);
    void AddChildObject(GameObject* _ParentObject, GameObject* _ChildObject, const std::wstring& _BoneSocketName);
    void DestroyGameObject(GameObject* _Target);
    void WindowResize(int width, int height);
    void CloneGameObject(GameObject* _OriginObj, GameObject* _OriginParentObj);

    void DrawDebugLine(const Matrix& _WorldMat, Vec3 _p1, Vec3 _p2, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);
    void DrawDebugLine(Vec3 _vWorldPos, Vec3 _vDir, float _fLength, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);

    void DrawDebugRect(const Matrix& _WorldMat, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);
    void DrawDebugRect(Vec3 _vWorldPos, Vec3 _vWorldScale, Vec3 _vWorldRot, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);

    void DrawDebugCircle(const Matrix& _WorldMat, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);
    void DrawDebugCircle(Vec3 _vWorldPos, float _fRadius, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);

    void DrawDebugCross(Vec3 _vWorldPos, float _fScale, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);

    void DrawDebugBox(const Matrix& _WorldMat, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);
    void DrawDebugBox(Vec3 _vWorldPos, Vec3 _vWorldScale, Vec3 _vWorldRot, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);

    void DrawDebugSphere(const Matrix& _WorldMat, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);
    void DrawDebugSphere(Vec3 _vWorldPos, float _fRadius, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);

    void DrawDebugCone(const Matrix& _WorldMat, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);

    void DrawDebugCapsule(const Matrix& _WorldMat, float _fRadius, float _HalfHeight, AXIS_TYPE _Axis, Vec3 _Color, bool _bDepthTest,
                          float _Duration = 0.f);

    void DrawDebugPolygon(const Matrix& _WorldMat, Vec3 _Color, const vector<Vec2>& _Polygon, bool _bDepthTest, float _Duration = 0.f);
    void DrawDebugPolygon(Vec3 _vWorldPos, Vec3 _vWorldScale, Vec3 _vWorldRot, Vec3 _Color, const vector<Vec2>& _Polygon, bool _bDepthTest,
                          float _Duration = 0.f);

    void DrawDebugFrustum(const Vec3 WorldVertex[8], Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);
    void DrawDebugMesh(const Matrix& _WorldMat, Ptr<Mesh> _pMesh, Vec3 _Color, bool _bDepthTest, float _Duration = 0.f);

    void ScreenShot();
    void MouseColorPicking(Vec2 MousePos);
    void MouseCollision2DPicking(Vec2 MousePos);
    void MouseCollisionPicking(Vec2 MousePos);

    void AddComponent(GameObject* _pObj, COMPONENT_TYPE _type);
    void RemoveComponent(GameObject* _pObj, COMPONENT_TYPE _type);
    void RemoveScript(GameObject* _pObj, Script* _script);
    void LayerChange(GameObject* _pObj, int LayerIdx);

    void ChangeLevel(Level* _NextLevel, LEVEL_STATE _NextState);
    void ChangeLevelState(Level* _NextLevel, LEVEL_STATE _NextState);

    void DeleteAsset(ASSET_TYPE _type, Ptr<Asset> _Asset);

    void Physics2D_Event(GameObject* _pObj, Physics2D_EVENT_TYPE _Type);
    void Physics_Event(GameObject* _pObj, Physics_EVENT_TYPE _Type);

    void Play2DSound(const wstring& _SoundPath, int _Loop, float _Volume, bool _Overlap = false, bool _Reset = true);
    void Play3DSound(const wstring& _SoundPath, Vec3 _WorldPos, int _Loop, float _Volume, bool _Overlap = false, bool _Reset = true,
                     float _Mindistance = 100.f, float _Maxdistance = 1000.f);

    void PlayBGM(const wstring& _SoundPath, float _Volume);
    void PauseSound(const wstring& _SoundPath);
    void StopSound(const wstring& _SoundPath);
    void StopAllSound();
}

int GetRandomInt(int _Min, int _Max);
float GetRandomfloat(float _Min, float _Max);
float Lerp(float A, float B, float Alpha);

// Coordinate Transformation
Vec4 PositionToNDC(Vec3 _Position);
Vec2 NDCToUV(Vec3 _NDC);

string ToString(const wstring& wstr);
wstring ToWstring(const string& str);
string currentDateTime();
Vec4 HashIDToColor(int hash);
void ReadImage(const std::string filename, std::vector<uint8_t>& image, int& width, int& height);
ComPtr<ID3D11Texture2D> CreateStagingTexture(const int width, const int height, const std::vector<uint8_t>& image,
                                             const DXGI_FORMAT pixelFormat = DXGI_FORMAT_R8G8B8A8_UNORM, const int mipLevels = 1,
                                             const int arraySize = 1);

Matrix GetMatrixFromFbxMatrix(FbxAMatrix& _mat);
FbxAMatrix GetFbxMatrixFromMatrix(Matrix& _mat);

// DXGI_FORMAT -> Size(Byte)
int GetSizeofFormat(DXGI_FORMAT _eFormat);

Vec3 QuaternionToEulerAngles(Quaternion q);

// =====================================
// Save / Load
// =====================================
UINT SaveWStringToFile(const wstring& _str, FILE* _File);
UINT LoadWStringFromFile(wstring& _str, FILE* _File);

} // namespace forest

#include "AssetMgr.h"

namespace forest
{
template <typename T>
UINT SaveAssetRef(Ptr<T> _Asset, FILE* _File)
{
    UINT MemoryByte = 0;

    bool bAssetExist = false;
    _Asset == nullptr ? bAssetExist = false : bAssetExist = true;

    fwrite(&bAssetExist, sizeof(bool), 1, _File);
    MemoryByte += sizeof(bool);

    if (bAssetExist)
    {
        MemoryByte += SaveWStringToFile(_Asset->GetKey(), _File);
        MemoryByte += SaveWStringToFile(_Asset->GetRelativePath(), _File);
    }

    return MemoryByte;
}

template <typename T>
UINT LoadAssetRef(Ptr<T>& _Asset, FILE* _File)
{
    UINT MemoryByte = 0;

    bool bAssetExist = false;
    fread(&bAssetExist, sizeof(bool), 1, _File);
    MemoryByte += sizeof(bool);

    if (bAssetExist)
    {
        wstring strKey, strRelativePath;
        MemoryByte += LoadWStringFromFile(strKey, _File);
        MemoryByte += LoadWStringFromFile(strRelativePath, _File);

        _Asset = AssetMgr::GetInst()->Load<T>(strKey, strRelativePath);
    }

    return MemoryByte;
}

wstring OpenFileDialog(const wstring& strRelativePath, const wchar_t* filter = L"All\0*.*\0"); // returns full path
wstring SaveFileDialog(const wstring& strRelativePath, const wchar_t* filter = L"All\0*.*\0"); // returns full path
void OpenFileDialog(vector<wstring>& _FilesName, const wstring& _RelativePath = L"",
                    const vector<std::pair<wstring, wstring>>& filter = {
                        {L"All Files", L"*.*"}, {L"Text Files", L"*.txt"}, {L"FBX Files", L"*.fbx"}});
Vec2 LoadMeta(const wstring& _strMetaRelativePath);

// =====================================
// ImGui Utility
// =====================================
bool ImGui_DrawVec3Control(const string& label, Vec3& values, float speed = 0.1f, float min = 0.f, float max = 0.f, float resetValue = 0.0f,
                           float columnWidth = 100.0f);
string ImGui_LabelPrefix(const char* const label, float alignment = 0.5f);
bool ImGui_ComboUI(const string& caption, string& current_item, const std::vector<string>& items);
template <typename T>
bool ImGui_ComboUI(const string& caption, string& current_item, const std::map<std::wstring, T>& items);
bool ImGui_TexturesComboUI(const string& caption, string& current_item);
bool ImGui_AlignButton(const char* label, float alignment = 0.5f);
void ImGui_InputText(const char* label, const string& Text, float alignment = 0.5f);

bool ImGui_BufferingBar(const char* label, float value, const ImVec2& size_arg, const ImU32& bg_col, const ImU32& fg_col);
bool ImGui_Spinner(const char* label, float radius, int thickness, const ImU32& color);

void ImGui_SetWindowClass(EDITOR_TYPE _Type);

// =====================================
// template
// =====================================
template <typename T>
inline bool ImGui_ComboUI(const string& caption, string& current_item, const std::map<std::wstring, T>& items)
{
    static ImGuiTextFilter filter;
    bool changed = false;

    if (ImGui::BeginCombo(caption.c_str(), current_item.c_str()))
    {
        filter.Draw(ImGui_LabelPrefix("Filter").c_str());
        ImGui::Separator();

        if (ImGui::Selectable("...", false))
        {
            current_item = string();
            changed = true;
        }

        for (const auto& iter : items)
        {
            std::string strKey = ToString(iter.first);
            bool is_selected = (current_item == strKey);

            if (!filter.PassFilter(strKey.c_str()))
                continue;

            if (ImGui::Selectable(strKey.c_str(), is_selected))
            {
                current_item = strKey;
                changed = true;
            }

            if (is_selected)
            {
                ImGui::SetItemDefaultFocus();
            }
        }

        ImGui::EndCombo();
    }

    return changed;
}

template <typename T, UINT SIZE>
void Delete_Array(T* (&Arr)[SIZE])
{
    for (size_t i = 0; i < SIZE; ++i)
    {
        if (nullptr != Arr[i])
        {
            delete Arr[i];
            Arr[i] = nullptr;
        }
    }
}

template <typename T>
void Delete_Vec(vector<T>& _vec)
{
    for (size_t i = 0; i < _vec.size(); ++i)
    {
        if (nullptr != _vec[i])
        {
            delete _vec[i];
            _vec[i] = nullptr;
        }
    }

    _vec.clear();
}

template <typename T1, typename T2>
void Delete_Map(map<T1, T2>& _map)
{
    for (const auto& pair : _map)
    {
        if (nullptr != pair.second)
            delete pair.second;
    }
    _map.clear();
}
} // namespace forest
