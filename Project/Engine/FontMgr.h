#pragma once
#include <FontEngine/FW1FontWrapper.h>
#include <FontEngine/FW1CompileSettings.h>

#ifdef _DEBUG
    #pragma comment(lib, "FontEngine/FW1FontWrapper_debug")
#else
    #pragma comment(lib, "FontEngine/FW1FontWrapper")
#endif


namespace forest
{
inline constexpr UINT FontRGBA(float r, float g, float b, float a)
{
    return ((((BYTE)a << 24) | (BYTE)b << 16) | (BYTE)g << 8) | (BYTE)r;
}

class FontMgr : public Singleton<FontMgr>
{
private:
    IFW1Factory* m_pFW1Factory;
    IFW1FontWrapper* m_pFontWrapper;

public:
    void init();
    void DrawFont(const wchar_t* _pStr, float _fPosX, float _fPosY, float _fFontSize, UINT _Color);

public:
    FontMgr();
    ~FontMgr();
};

} // namespace forest
