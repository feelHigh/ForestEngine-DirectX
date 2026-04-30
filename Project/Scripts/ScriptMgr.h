#pragma once

#include <vector>
#include <string>

namespace forest
{
enum SCRIPT_TYPE
{
	MODELEDITORCAMERAMOVESCRIPT,
	CAMERAMOVESCRIPT,
	ENGINETESTSCRIPT,
	END,
};

using namespace std;

class Script;

class ScriptMgr
{
public:
	static void GetScriptInfo(vector<wstring>& _vec);
	static Script* GetScript(const wstring& _strScriptName);
	static Script* GetScript(UINT _iScriptType);
	static const wchar_t* GetScriptName(Script* _pScript);
};

} // namespace forest
