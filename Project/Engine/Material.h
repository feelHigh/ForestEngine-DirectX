#pragma once
#include "Asset.h"

#include "Texture.h"
#include "GraphicsShader.h"


namespace forest
{
class Material : public Asset
{
private:
    tMtrlConst m_const;
    Ptr<Texture> m_arrTex[(UINT)TEX_PARAM::TEX_END];
    Ptr<GraphicsShader> m_pShader;

public:
    void SetMaterialCoefficient(Vec4 _vAlbe = Vec4(), Vec4 _vDiff = Vec4(), Vec4 _vSpec = Vec4(), float _vMetal = 0.f, float _vRough = 0.f,
                                Vec4 _vEmis = Vec4())
    {
        m_const.mtrl.vAlbedo = _vAlbe;
        m_const.mtrl.vDiffuse = _vDiff;
        m_const.mtrl.vSpecular = _vSpec;
        m_const.mtrl.vMetallic = _vMetal;
        m_const.mtrl.vRoughness = _vRough;
        m_const.mtrl.vEmission = _vEmis;
    }

    void SetAlbedo(Vec4 _Albedo) { m_const.mtrl.vAlbedo = _Albedo; }
    Vec4 GetAlbedo() const { return m_const.mtrl.vAlbedo; }

    void SetDiffuse(Vec4 _Diffuse) { m_const.mtrl.vDiffuse = _Diffuse; }
    Vec4 GetDiffuse() const { return m_const.mtrl.vDiffuse; }

    void SetSpecular(Vec4 _Specular) { m_const.mtrl.vSpecular = _Specular; }
    Vec4 GetSpecular() const { return m_const.mtrl.vSpecular; }

    void SetMetallic(float _Metallic) { m_const.mtrl.vMetallic = _Metallic; }
    float GetMetallic() const { return m_const.mtrl.vMetallic; }

    void SetRoughness(float _Roughness) { m_const.mtrl.vRoughness = _Roughness; }
    float GetRoughness() const { return m_const.mtrl.vRoughness; }

    void SetEmission(Vec4 _Emission) { m_const.mtrl.vEmission = _Emission; }
    Vec4 GetEmission() const { return m_const.mtrl.vEmission; }

    void SetAnim3D(bool _bUseAnim) { m_const.arrAnimData[0] = (int)_bUseAnim; }
    void SetBoneCount(int _iBoneCount) { m_const.arrAnimData[1] = _iBoneCount; }

    void SetMotionBlur(bool _bUse) { m_const.bMotionBlur = (int)_bUse; }

    template <typename T>
    void SetScalarParam(SCALAR_PARAM _ParamType, const T& _Value);
    void* GetScalarParam(SCALAR_PARAM _ParamType);

    void SetTexParam(TEX_PARAM _Param, Ptr<Texture> _Tex) { m_arrTex[(UINT)_Param] = _Tex; }
    Ptr<Texture> GetTexParam(TEX_PARAM _param) const { return m_arrTex[(UINT)_param]; }

    void SetShader(Ptr<GraphicsShader> _Shader) { m_pShader = _Shader; }
    Ptr<GraphicsShader> GetShader() const { return m_pShader; }

public:
    void UpdateData();
    void UpdateData_Inst();

public:
    const tMtrlConst& GetMtrlConst() const { return m_const; }

public:
    virtual int Save(const wstring& _strRelativePath) override;
    virtual int Load(const wstring& _strFilePath) override;

    CLONE(Material);

public:
    Material(bool _bEngineAsset = false);
    virtual ~Material();

    friend class MaterialEditor;
};

template <typename T>
void Material::SetScalarParam(SCALAR_PARAM _ParamType, const T& _Value)
{
    const T* pValue = &_Value;

    switch (_ParamType)
    {
    case INT_0:
    case INT_1:
    case INT_2:
    case INT_3:
        m_const.arrInt[_ParamType] = *((int*)pValue);
        break;

    case FLOAT_0:
    case FLOAT_1:
    case FLOAT_2:
    case FLOAT_3:
        m_const.arrFloat[_ParamType - FLOAT_0] = *((float*)pValue);
        break;

    case VEC2_0:
    case VEC2_1:
    case VEC2_2:
    case VEC2_3:
        m_const.arrVec2[_ParamType - VEC2_0] = *((Vec2*)pValue);

        break;
    case VEC4_0:
    case VEC4_1:
    case VEC4_2:
    case VEC4_3:
        m_const.arrVec4[_ParamType - VEC4_0] = *((Vec4*)pValue);

        break;
    case MAT_0:
    case MAT_1:
    case MAT_2:
    case MAT_3:
        m_const.arrMat[_ParamType - MAT_0] = *((Matrix*)pValue);
        break;
    }
}
} // namespace forest
