#include "pch.h"
#include "PathMgr.h"


namespace forest
{
wchar_t PathMgr::g_szOutput[255] = {};
wchar_t PathMgr::g_szContent[255] = {};

void PathMgr::init()
{
    // executable path
    GetCurrentDirectory(255, g_szContent);

    size_t Len = wcslen(g_szContent);

    for (size_t i = Len - 1; i >= 0; --i)
    {
        if ('\\' == g_szContent[i])
        {
            g_szContent[i + 1] = '\0';
            break;
        }
    }

    wcscpy_s(g_szOutput, g_szContent);
    wcscat_s(g_szContent, 255, L"content\\");
}

wstring PathMgr::GetRelativePath(const wstring& _FullPath)
{
    wstring strContentPath = GetContentPath();

    // fail if input path doesn't contain the content path
    if (-1 == _FullPath.find(strContentPath, 0))
        return wstring();

    // strip the content path prefix
    wstring strRelativePath = _FullPath.substr(strContentPath.length(), _FullPath.length());

    return strRelativePath;
}

} // namespace forest
