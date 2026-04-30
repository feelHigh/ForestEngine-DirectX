#include "pch.h"
#include "ScriptMgr.h"

#include "ModelEditorCameraMoveScript.h"
#include "CameraMoveScript.h"
#include "EngineTestScript.h"

namespace forest
{

void ScriptMgr::GetScriptInfo(vector<wstring>& _vec)
{
	_vec.push_back(L"ModelEditorCameraMoveScript");
	_vec.push_back(L"CameraMoveScript");
	_vec.push_back(L"EngineTestScript");
}

Script* ScriptMgr::GetScript(const wstring& _strScriptName)
{
	if (L"ModelEditorCameraMoveScript" == _strScriptName)
		return new ModelEditorCameraMoveScript;
	if (L"CameraMoveScript" == _strScriptName)
		return new CameraMoveScript;
	if (L"EngineTestScript" == _strScriptName)
		return new EngineTestScript;
	return nullptr;
}

Script* ScriptMgr::GetScript(UINT _iScriptType)
{
	switch (_iScriptType)
	{
	case (UINT)SCRIPT_TYPE::MODELEDITORCAMERAMOVESCRIPT:
		return new ModelEditorCameraMoveScript;
	case (UINT)SCRIPT_TYPE::CAMERAMOVESCRIPT:
		return new CameraMoveScript;
	case (UINT)SCRIPT_TYPE::ENGINETESTSCRIPT:
		return new EngineTestScript;
	}
	return nullptr;
}

const wchar_t* ScriptMgr::GetScriptName(Script* _pScript)
{
	switch ((SCRIPT_TYPE)_pScript->GetScriptType())
	{
	case SCRIPT_TYPE::MODELEDITORCAMERAMOVESCRIPT:
		return L"ModelEditorCameraMoveScript";
	case SCRIPT_TYPE::CAMERAMOVESCRIPT:
		return L"CameraMoveScript";
	case SCRIPT_TYPE::ENGINETESTSCRIPT:
		return L"EngineTestScript";
	}
	return nullptr;
}

} // namespace forest
