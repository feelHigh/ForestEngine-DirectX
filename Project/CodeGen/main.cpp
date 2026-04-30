#include "pch.h"
#include "PathMgr.h"

#include <fstream>
#include <iostream>

vector<wstring> g_vecName;

// If `name` begins with `C` followed by an uppercase letter (the codebase's
// pre-Phase-9 type convention, e.g. "CameraMoveScript"), strip the leading
// `C`. Otherwise return `name` unchanged. This lets the generator survive
// across the 9c rename: pre-9c filenames `Foo.h` and post-9c filenames
// `Foo.h` both yield the same emitted class name `Foo`.
static wstring StripCPrefix(const wstring& name)
{
    if (name.size() >= 2 && name[0] == L'C' && iswupper(name[1]))
    {
        return name.substr(1);
    }
    return name;
}

void NameInput()
{
    wstring strProjPath = PathMgr::GetProjectPath();
    wstring filterPath = strProjPath + L"Scripts\\Scripts.vcxproj.filters";

    wifstream fin;
    fin.open(filterPath);
    wstring line;
    wstring header;
    bool isheader = false;
    wcout << L"Script!!=======================" << endl;
    while (getline(fin, line))
    {

        if (line.find(L".cpp") != string::npos)
        {
            isheader = false;
            continue;
        }

        if (line.find(L".h") != string::npos)
        {
            int start = line.find(L"\"");
            int end = line.find(L".");

            header = line.substr(start + 1, end - start - 1);
            isheader = true;
        }

        if (line.find(L"<Filter>Scripts") != string::npos)
        {
            if (isheader)
            {
                wcout << header << endl;
                g_vecName.push_back(header);
            }
        }
    }
}

int main()
{
    PathMgr::init();
    wstring strProjPath = PathMgr::GetProjectPath();
    wstring strCppPath = strProjPath + L"Scripts\\ScriptMgr.cpp";
    wstring strHeaderPath = strProjPath + L"Scripts\\ScriptMgr.h";
    wstring strFilterPath = strProjPath + L"Scripts\\Scripts.vcxproj.filters";

    // 1. Discover every script that currently exists.
    wstring strScriptIncludePath = PathMgr::GetIncludePath();
    wstring strScriptCode = strScriptIncludePath + L"Scripts\\";

    WIN32_FIND_DATA tData = {};
    HANDLE handle = FindFirstFile(wstring(strScriptCode + L"\\*.h").c_str(), &tData);

    NameInput();


    if (INVALID_HANDLE_VALUE == handle)
        return 0;

    // Read the exception list.
    wifstream fin;
    wstring line;
    vector<wstring> strExept;
    fin.open(L"exeptlist.txt");

    while (getline(fin, line))
    {
        strExept.push_back(line);

    }


    vector<wstring>::iterator iter = g_vecName.begin();

    while (iter != g_vecName.end())
    {
        bool isExept = false;

        for (size_t i = 0; i < strExept.size(); ++i)
        {
            if (iter->find(strExept[i])!= wstring::npos)
            {
                isExept = true;
                break;
            }
        }

        if (isExept)
        {
            iter = g_vecName.erase(iter);
        }
        else
        {
            iter++;
        }

    }

    FindClose(handle);


    FILE* pFile = NULL;

    //=================
    // Write ScriptMgr.h
    //=================
    _wfopen_s(&pFile, strHeaderPath.c_str(), L"w");
    fwprintf_s(pFile, L"#pragma once\n\n");
    fwprintf_s(pFile, L"#include <vector>\n");
    fwprintf_s(pFile, L"#include <string>\n\n");

    fwprintf_s(pFile, L"namespace forest\n{\n");

    fwprintf_s(pFile, L"enum SCRIPT_TYPE\n{\n");
    for (UINT i = 0; i < g_vecName.size(); ++i)
    {
        wstring stripped = StripCPrefix(g_vecName[i]);
        wstring strScriptUpperName = L"";
        for (UINT j = 0; j < stripped.size(); ++j)
        {
            strScriptUpperName += toupper(stripped[j]);
        }

        fwprintf_s(pFile, L"\t");
        fwprintf_s(pFile, strScriptUpperName.c_str());
        fwprintf_s(pFile, L",\n");
    }
    fwprintf_s(pFile, L"\tEND,\n");
    fwprintf_s(pFile, L"};\n\n");

    fwprintf_s(pFile, L"using namespace std;\n\n");
    fwprintf_s(pFile, L"class Script;\n\n");

    fwprintf_s(pFile, L"class ScriptMgr\n{\n");
    fwprintf_s(pFile, L"public:\n\tstatic void GetScriptInfo(vector<wstring>& _vec);\n");
    fwprintf_s(pFile, L"\tstatic Script* GetScript(const wstring& _strScriptName);\n");
    fwprintf_s(pFile, L"\tstatic Script* GetScript(UINT _iScriptType);\n");
    fwprintf_s(pFile, L"\tstatic const wchar_t* GetScriptName(Script* _pScript);\n};\n\n");

    fwprintf_s(pFile, L"} // namespace forest\n");

    fclose(pFile);

    //====================
    // Write ScriptMgr.cpp
    //====================
    _wfopen_s(&pFile, strCppPath.c_str(), L"w");

    // Emit headers
    fwprintf_s(pFile, L"#include \"pch.h\"\n");
    fwprintf_s(pFile, L"#include \"ScriptMgr.h\"\n\n");

    for (UINT i = 0; i < g_vecName.size(); ++i)
    {
        fwprintf_s(pFile, L"#include \"");
        fwprintf_s(pFile, g_vecName[i].c_str());
        fwprintf_s(pFile, L".h\"\n");
    }

    fwprintf_s(pFile, L"\nnamespace forest\n{\n");

    // Emit first function
    fwprintf_s(pFile, L"\nvoid ScriptMgr::GetScriptInfo(vector<wstring>& _vec)\n{\n");

    for (UINT i = 0; i < g_vecName.size(); ++i)
    {
        wstring stripped = StripCPrefix(g_vecName[i]);
        fwprintf_s(pFile, L"\t_vec.push_back(L\"");
        fwprintf_s(pFile, stripped.c_str());
        fwprintf_s(pFile, L"\");\n");
    }
    fwprintf_s(pFile, L"}\n\n");

    // Emit second function
    fwprintf_s(pFile, L"Script* ScriptMgr::GetScript(const wstring& _strScriptName)\n{\n");

    for (UINT i = 0; i < g_vecName.size(); ++i)
    {
        wstring stripped = StripCPrefix(g_vecName[i]);
        fwprintf_s(pFile, L"\tif (L\"");
        fwprintf_s(pFile, stripped.c_str());
        fwprintf_s(pFile, L"\" == _strScriptName)\n");
        fwprintf_s(pFile, L"\t\treturn new ");
        fwprintf_s(pFile, stripped.c_str());
        fwprintf_s(pFile, L";\n");
    }
    fwprintf_s(pFile, L"\treturn nullptr;\n}\n\n");

    // Emit third function
    fwprintf_s(pFile, L"Script* ScriptMgr::GetScript(UINT _iScriptType)\n{\n");

    fwprintf_s(pFile, L"\tswitch (_iScriptType)\n\t{\n");
    for (UINT i = 0; i < g_vecName.size(); ++i)
    {
        wstring stripped = StripCPrefix(g_vecName[i]);
        wstring strScriptUpperName = L"";
        for (UINT j = 0; j < stripped.size(); ++j)
        {
            strScriptUpperName += toupper(stripped[j]);
        }

        fwprintf_s(pFile, L"\tcase (UINT)SCRIPT_TYPE::");
        fwprintf_s(pFile, strScriptUpperName.c_str());
        fwprintf_s(pFile, L":\n");

        fwprintf_s(pFile, L"\t\treturn new ");
        fwprintf_s(pFile, stripped.c_str());
        fwprintf_s(pFile, L";\n");
    }

    fwprintf_s(pFile, L"\t}\n\treturn nullptr;\n}\n\n");

    // Emit fourth function
    fwprintf_s(pFile, L"const wchar_t* ScriptMgr::GetScriptName(Script* _pScript)\n{\n");
    fwprintf_s(pFile, L"\tswitch ((SCRIPT_TYPE)_pScript->GetScriptType())\n\t{\n");
    for (UINT i = 0; i < g_vecName.size(); ++i)
    {
        wstring stripped = StripCPrefix(g_vecName[i]);
        fwprintf_s(pFile, L"\tcase SCRIPT_TYPE::");

        wstring strScriptUpperName = L"";
        for (UINT j = 0; j < stripped.size(); ++j)
        {
            strScriptUpperName += toupper(stripped[j]);
        }

        fwprintf_s(pFile, strScriptUpperName.c_str());

        fwprintf_s(pFile, L":\n\t\treturn ");
        fwprintf_s(pFile, L"L\"");
        fwprintf_s(pFile, stripped.c_str());
        fwprintf_s(pFile, L"\";\n");
    }

    fwprintf_s(pFile, L"\t}\n\treturn nullptr;\n}\n\n");
    fwprintf_s(pFile, L"} // namespace forest\n");

    fclose(pFile);

    // Save info for comparison on the next run
    _wfopen_s(&pFile, L"ScriptList.txt", L"w");

    for (UINT i = 0; i < g_vecName.size(); ++i)
    {
        fwprintf_s(pFile, g_vecName[i].c_str());
        fwprintf_s(pFile, L"\n");
    }

    fclose(pFile);

    return 0;
}
