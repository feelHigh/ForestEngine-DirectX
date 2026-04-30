#include "pch.h"
#include "Shader.h"


namespace forest
{
Shader::Shader(ASSET_TYPE _Type)
    : Asset(_Type, true)
    , m_compileFlags(0)
{
#if defined(DEBUG) || defined(_DEBUG)
    m_compileFlags = D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif
}

Shader::~Shader()
{
}

} // namespace forest
