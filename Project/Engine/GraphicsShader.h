#pragma once
#include "Shader.h"


namespace forest
{
struct tScalarParam
{
    SCALAR_PARAM Type;
    string Desc;
    float DragSpeed;
};

struct tTexParam
{
    TEX_PARAM Type;
    string Desc;
};

class GraphicsShader : public Shader
{
private:
    ComPtr<ID3DBlob> m_vSBlob;
    ComPtr<ID3DBlob> m_vSInstBlob;
    ComPtr<ID3DBlob> m_hSBlob;
    ComPtr<ID3DBlob> m_dSBlob;
    ComPtr<ID3DBlob> m_gSBlob;
    ComPtr<ID3DBlob> m_pSBlob;

    ComPtr<ID3D11VertexShader> m_vS;
    ComPtr<ID3D11VertexShader> m_vSInst;
    ComPtr<ID3D11HullShader> m_hS;
    ComPtr<ID3D11DomainShader> m_dS;
    ComPtr<ID3D11GeometryShader> m_gS;
    ComPtr<ID3D11PixelShader> m_pS;

    ComPtr<ID3D11InputLayout> m_layout;
    ComPtr<ID3D11InputLayout> m_layoutInst;

    D3D11_PRIMITIVE_TOPOLOGY m_topology;

    // Rasterizer State
    RS_TYPE m_rSType;

    // OutputMerge
    // DepthStencilState
    DS_TYPE m_dSType;

    // BlendState
    BS_TYPE m_bSType;

    // Shader Domain
    SHADER_DOMAIN m_domain;

    // shader parameter lists (exposed in inspector)
    vector<tScalarParam> m_scalarParam;
    vector<tTexParam> m_texParam;

public:
    int CreateVertexShader(const wstring& _strRelativePath, const string& _strFuncName);
    int CreateHullShader(const wstring& _strRelativePath, const string& _strFuncName);
    int CreateDomainShader(const wstring& _strRelativePath, const string& _strFuncName);
    int CreateGeometryShader(const wstring& _strRelativePath, const string& _strFuncName);
    int CreatePixelShader(const wstring& _strRelativePath, const string& _strFuncName);

    void SetTopology(D3D11_PRIMITIVE_TOPOLOGY _Topology) { m_topology = _Topology; }
    void SetRSType(RS_TYPE _Type) { m_rSType = _Type; }
    void SetDSType(DS_TYPE _Type) { m_dSType = _Type; }
    void SetBSType(BS_TYPE _Type) { m_bSType = _Type; }
    void SetDomain(SHADER_DOMAIN _domain) { m_domain = _domain; }

    D3D11_PRIMITIVE_TOPOLOGY GetTopology() const { return m_topology; }
    RS_TYPE GetRSType() const { return m_rSType; }
    DS_TYPE GetDSType() const { return m_dSType; }
    BS_TYPE GetBSType() const { return m_bSType; }
    SHADER_DOMAIN GetDomain() const { return m_domain; }

    ComPtr<ID3D11VertexShader> GetVSInst() const { return m_vSInst; }

    void AddScalarParam(SCALAR_PARAM _Param, const string& _Desc, float _DragSpeed = 1.f)
    {
        m_scalarParam.push_back(tScalarParam{_Param, _Desc, _DragSpeed});
    }
    void AddTexParam(TEX_PARAM _Param, const string& _Desc) { m_texParam.push_back(tTexParam{_Param, _Desc}); }
    const vector<tScalarParam>& GetScalarParam() const { return m_scalarParam; }
    const vector<tTexParam>& GetTexParam() const { return m_texParam; }

public:
    virtual int UpdateData() override;
    int UpdateData_Inst();

public:
    GraphicsShader();
    virtual ~GraphicsShader();
};

} // namespace forest
