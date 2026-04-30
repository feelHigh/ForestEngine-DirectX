#include "pch.h"
#include "LevelEditor.h"
#include "Engine.h"

#include "TaskMgr.h"
#include "Camera.h"
#include "Transform.h"

#include "LevelMgr.h"
#include "KeyMgr.h"
#include "EditorMgr.h"
#include "PathMgr.h"
#include "TimeMgr.h"
#include "RenderMgr.h"
#include "AssetMgr.h"
#include <Scripts/ScriptMgr.h>
#include "Physics2DMgr.h"
#include "PhysicsMgr.h"

#include "Level.h"
#include "Layer.h"
#include "Script.h"
#include "MRT.h"

#include "LevelSaveLoad.h"
#include "MaterialEditor.h"
#include "TileMapEditor.h"


namespace forest
{
LevelEditor::LevelEditor()
    : Editor(EDITOR_TYPE::LEVEL)
    , m_viewportFocused(false)
    , m_viewportHovered(false)
    , m_outliner()
    , m_contentBrowser()
    , m_gizmoType(ImGuizmo::OPERATION::TRANSLATE)
    , m_gizmoMode(ImGuizmo::MODE::WORLD)
    , m_bEnableGizmo(true)
    , m_bShowEditor{}
    , m_playButtonTex(nullptr)
    , m_simulateButtonTex(nullptr)
    , m_stepButtonTex(nullptr)
    , m_pauseButtonTex(nullptr)
    , m_stopButtonTex(nullptr)
    , m_translateButtonTex(nullptr)
    , m_rotateButtonTex(nullptr)
    , m_scaleButtonTex(nullptr)
    , m_localButtonTex(nullptr)
    , m_worldButtonTex(nullptr)
    , m_modalAssetType(ASSET_TYPE::END)
    , m_bShowWorldSettings(true)
    , m_bShowViewport(true)
    , m_bShowIDMap(false)
    , m_bShowOutliner(true)
    , m_bShowContentBrowser(false)
    , m_bShowToolbar(true)
    , m_bShowAssets(true)
    , m_bShowOutputLog(true)
    , m_bShowPhysics2DMgr(false)
    , m_bShowPhysicsMgr(false)
    , m_bShowTagsAndLayers(false)
    , m_bShowMRT(false)
    , m_bShowSSAO(false)
{
}

LevelEditor::~LevelEditor()
{
}

void LevelEditor::init()
{
    m_outliner.init();
    m_contentBrowser.init();

    m_playButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/PlayButton.png", L"Icons/PlayButton.png");
    m_simulateButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/SimulateButton.png", L"Icons/SimulateButton.png");
    m_stepButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/StepButton.png", L"Icons/StepButton.png");
    m_pauseButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/PauseButton.png", L"Icons/PauseButton.png");
    m_stopButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/StopButton.png", L"Icons/StopButton.png");
    m_translateButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/translate.png", L"Icons/translate.png");
    m_rotateButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/rotate.png", L"Icons/rotate.png");
    m_scaleButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/scale.png", L"Icons/scale.png");
    m_localButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/local.png", L"Icons/local.png");
    m_worldButtonTex = AssetMgr::GetInst()->Load<Texture>(L"Icons/global.png", L"Icons/global.png");

    OutputLog::GetInst()->init();
}

void LevelEditor::tick()
{
    // =========================
    // Editor Tick
    // =========================
    for (UINT i = 0; i < (UINT)EDITOR_TYPE::END; i++)
    {
        if (i == (UINT)EDITOR_TYPE::LEVEL || !m_bShowEditor[i])
            continue;

        EditorMgr::GetInst()->GetEditor((EDITOR_TYPE)i)->tick();
    }
}

void LevelEditor::finaltick()
{
    static bool prevUsingGuizmo = false;

    GameObject* pSelectedObj = EditorMgr::GetInst()->GetSelectedObject();

    // hold Alt while gizmo-translating to clone the object
    if (nullptr != pSelectedObj && !prevUsingGuizmo && ImGuizmo::IsUsing() && (ImGuizmo::OPERATION::TRANSLATE & m_gizmoType) &&
        (KEY_TAP(KEY::LALT) || KEY_PRESSED(KEY::LALT)))
    {
        GamePlayStatic::CloneGameObject(pSelectedObj, pSelectedObj->GetParent());
    }

    prevUsingGuizmo = ImGuizmo::IsUsing();

    // =========================
    // Editor Final Tick
    // =========================
    for (UINT i = 0; i < (UINT)EDITOR_TYPE::END; i++)
    {
        if (i == (UINT)EDITOR_TYPE::LEVEL || !m_bShowEditor[i])
            continue;

        EditorMgr::GetInst()->GetEditor((EDITOR_TYPE)i)->finaltick();
    }
}

void LevelEditor::render()
{
    // Menu Bar
    render_MenuBar();

    // =====================================
    // DockSpace
    // =====================================
    ImGuiWindowClass window_class;
    window_class.ClassId = ImGui::GetMainViewport()->ID;
    window_class.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoDockingSplitOther;
    window_class.DockingAllowUnclassed = true;

    ImGui::SetNextWindowClass(&window_class);
    ImGui::Begin(ToString(GetName()).c_str());

    ImGuiID dockSpace = ImGui::GetID("Level Editor DockSpace");
    ImGui::DockSpace(dockSpace);

    // Destroy Object
    GameObject* pSelectedObj = EditorMgr::GetInst()->GetSelectedObject();
    if (ImGui::IsItemHovered() && nullptr != pSelectedObj && KEY_TAP(KEY::DEL))
    {
        GamePlayStatic::DestroyGameObject(pSelectedObj);
    }

    // =====================================
    // Level Editor Render
    // =====================================

    // World Settings
    if (m_bShowWorldSettings)
        render_WorldSettings();

    // Viewport
    if (m_bShowViewport)
        render_Viewport();

    // ID Map
    if (m_bShowIDMap)
    {
        ImGui_SetWindowClass(GetEditorType());
        ImGui::Begin("Picking Color ID Map", &m_bShowIDMap);
        ImGui::Image((void*)RenderMgr::GetInst()->GetIDMapTex()->GetSRV().Get(), ImGui::GetContentRegionAvail());
        ImGui::End();
    }

    // Outliner Render
    if (m_bShowOutliner)
        m_outliner.render();

    // ContentBrowser Render
    if (m_bShowContentBrowser)
        m_contentBrowser.render();

    // UI Toolbar
    if (m_bShowToolbar)
        render_Toolbar();

    // Assets
    if (m_bShowAssets)
        render_Assets();

    // OutputLog
    if (m_bShowOutputLog)
        OutputLog::GetInst()->render(&m_bShowOutputLog);

    // Physics2DMgr
    if (m_bShowPhysics2DMgr)
        render_Physics2DMgr();

    // PhysicsMgr
    if (m_bShowPhysicsMgr)
        render_PhysicsMgr();

    // TagsAndLayers
    if (m_bShowTagsAndLayers)
        render_TagsAndLayers();

    // MRT
    if (m_bShowMRT)
        render_MRT();

    // SSAO
    if (m_bShowSSAO)
        render_SSAO();

    // Cam Preview
    render_CamPreview();

    //// ImGui Demo
    // static bool b = true;
    // ImGui::ShowDemoWindow(&b);

    //if (AssetMgr::GetInst()->IsAssetLoading())
    //{
    //    ImGui::Begin("Asset Loading", NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoDocking);

    //    const ImU32 col = ImGui::GetColorU32(ImVec4{0.2f, 0.45f, 0.811f, 1.0f});
    //    const ImU32 bg = ImGui::GetColorU32(ImVec4{0.258f, 0.258f, 0.258f, 1.0f});

    //    ImGui_Spinner("##spinner", 15, 6, col);
    //    ImGui_BufferingBar("##buffer_bar", AssetMgr::GetInst()->GetModelLoadingProgress(), ImVec2(400, 6), bg, col);

    //    ImGui::End();
    //}

    ImGui::End(); // dockspace End

    // =========================
    // Editor Render
    // =========================
    for (UINT i = 0; i < (UINT)EDITOR_TYPE::END; i++)
    {
        if (i == (UINT)EDITOR_TYPE::LEVEL || !m_bShowEditor[i])
            continue;

        EditorMgr::GetInst()->GetEditor((EDITOR_TYPE)i)->render(&m_bShowEditor[i]);
    }
}

void LevelEditor::render_MenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        // FPS
        ImGui::TextColored(ImVec4(108.f / 255.f, 172.f / 255.f, 150.f / 255.f, 1.0f), "FPS : %d", TimeMgr::GetInst()->GetFPS());

        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("New Default Level"))
            {
                GamePlayStatic::ChangeLevel(LevelMgr::GetInst()->CreateDefaultLevel(), LEVEL_STATE::STOP);
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Save Level"))
            {
                std::filesystem::path filePath = SaveFileDialog(L"Levels/", TEXT("Level File\0*.tLevel\0All Files(*.*)\0*.*\0"));

                wstring FileName = filePath.filename();
                if (!FileName.empty())
                {
                    // save level
                    LevelSaveLoad::SaveLevel(LevelMgr::GetInst()->GetCurrentLevel(), FileName);
                }
            }

            if (ImGui::MenuItem("Load Level"))
            {
                std::filesystem::path filePath = OpenFileDialog(L"Levels/", TEXT("Level File\0*.tLevel\0All Files(*.*)\0*.*\0"));

                wstring FileName = filePath.filename();
                if (!FileName.empty())
                {
                    Level* pLoadedLevel = LevelSaveLoad::LoadLevel(FileName);
                    GamePlayStatic::ChangeLevel(pLoadedLevel, LEVEL_STATE::STOP);
                }
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Editor"))
        {
            for (UINT i = 0; i < (UINT)EDITOR_TYPE::END; i++)
            {
                if (i == (UINT)EDITOR_TYPE::LEVEL)
                    continue;

                if (ImGui::MenuItem(ToString(EditorMgr::GetInst()->GetEditor((EDITOR_TYPE)i)->GetName()).c_str(), NULL, m_bShowEditor[i]))
                    m_bShowEditor[i] = !m_bShowEditor[i];
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Window"))
        {
            if (ImGui::MenuItem("World Settings", NULL, m_bShowWorldSettings))
                m_bShowWorldSettings = !m_bShowWorldSettings;

            if (ImGui::MenuItem("Viewport", NULL, m_bShowViewport))
                m_bShowViewport = !m_bShowViewport;

            if (ImGui::MenuItem("IDMap", NULL, m_bShowIDMap))
                m_bShowIDMap = !m_bShowIDMap;

            if (ImGui::MenuItem("Outliner", NULL, m_bShowOutliner))
                m_bShowOutliner = !m_bShowOutliner;

            if (ImGui::MenuItem("ContentBrowser", NULL, m_bShowContentBrowser))
                m_bShowContentBrowser = !m_bShowContentBrowser;

            if (ImGui::MenuItem("Toolbar", NULL, m_bShowToolbar))
                m_bShowToolbar = !m_bShowToolbar;

            if (ImGui::MenuItem("Assets", NULL, m_bShowAssets))
                m_bShowAssets = !m_bShowAssets;

            if (ImGui::MenuItem("Output Log", NULL, m_bShowOutputLog))
                m_bShowOutputLog = !m_bShowOutputLog;

            if (ImGui::MenuItem("Physics2D Manager", NULL, m_bShowPhysics2DMgr))
                m_bShowPhysics2DMgr = !m_bShowPhysics2DMgr;

            if (ImGui::MenuItem("Physics Manager", NULL, m_bShowPhysicsMgr))
                m_bShowPhysicsMgr = !m_bShowPhysicsMgr;

            if (ImGui::MenuItem("Tags & Layers", NULL, m_bShowTagsAndLayers))
                m_bShowTagsAndLayers = !m_bShowTagsAndLayers;

            if (ImGui::MenuItem("Multi Render Target", NULL, m_bShowMRT))
                m_bShowMRT = !m_bShowMRT;

            if (ImGui::MenuItem("SSAO", NULL, m_bShowSSAO))
                m_bShowSSAO = !m_bShowSSAO;

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Assets"))
        {
            if (ImGui::MenuItem("Create Material"))
                m_modalAssetType = ASSET_TYPE::MATERIAL;

            if (ImGui::MenuItem("Create Physics2D Material"))
                m_modalAssetType = ASSET_TYPE::PHYSICS2D_MATERIAL;

            if (ImGui::MenuItem("Create Physic Material"))
                m_modalAssetType = ASSET_TYPE::PHYSIC_MATERIAL;

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    // ======================
    // Create Asset Popup
    // ======================
    if (ASSET_TYPE::END != m_modalAssetType)
    {
        string popupID = ASSET_TYPE_STRING[(UINT)m_modalAssetType];
        popupID += "##Create Asset";
        ImGui::OpenPopup(popupID.c_str());
    }

    CreateAssetModal();
}

void LevelEditor::render_WorldSettings()
{
    ImGui_SetWindowClass(GetEditorType());
    ImGui::Begin("World Settings", &m_bShowWorldSettings);
    ImGui::Text("FPS : %d", TimeMgr::GetInst()->GetFPS());
    ImGui::Text("Delta Time : %.5f", DT_ENGINE);

    float TimeScale = TimeMgr::GetInst()->GetTimeScale();
    if (ImGui::DragFloat(ImGui_LabelPrefix("Time Scale").c_str(), &TimeScale, 0.01f, 0.f, 10.f))
        TimeMgr::GetInst()->SetTimeScale(TimeScale);

    ImGui::Text("Mouse Picking Mode");
    ImGui::SameLine();
    ImGui::Dummy(ImVec2(70.f, 0.f));
    ImGui::SameLine();
    ImGui::RadioButton("Color", (int*)&g_Global.g_MousePickingMode, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Physcis", (int*)&g_Global.g_MousePickingMode, 1);
    ImGui::SameLine();
    ImGui::RadioButton("Physcis2D", (int*)&g_Global.g_MousePickingMode, 2);

    bool bDebugRender = RenderMgr::GetInst()->IsShowDebugRender();
    if (ImGui::Checkbox("Show DebugRender", &bDebugRender))
        RenderMgr::GetInst()->SetShowDebugRender(bDebugRender);

    ImGui::Checkbox("Enable Gizmo", &m_bEnableGizmo);
    ImGui::Checkbox("Render Outline", (bool*)&g_Global.g_RenderOutline);
    ImGui::Checkbox("Draw WireFrame", (bool*)&g_Global.g_DrawAsWireFrame);

    bool bLockSelectedObject = EditorMgr::GetInst()->IsLockSelectedObject();
    if (ImGui::Checkbox("Lock Selected Object", &bLockSelectedObject))
        EditorMgr::GetInst()->LockSelectedObject(bLockSelectedObject);

    bool bEnableBloom = RenderMgr::GetInst()->IsEnableBloom();
    if (ImGui::Checkbox("Enable Bloom", &bEnableBloom))
        RenderMgr::GetInst()->SetEnableBloom(bEnableBloom);

    bool bEnableDepthMasking = RenderMgr::GetInst()->IsEnableDepthMasking();
    if (ImGui::Checkbox("Enable Depth Masking", &bEnableDepthMasking))
        RenderMgr::GetInst()->SetEnableDepthMasking(bEnableDepthMasking);

    bool bEnableDOF = RenderMgr::GetInst()->IsEnableDOF();
    if (ImGui::Checkbox("Enable Depth of Field", &bEnableDOF))
        RenderMgr::GetInst()->SetEnableDOF(bEnableDOF);

    bool bEnableMotionBlur = RenderMgr::GetInst()->IsEnableMotionBlur();
    if (ImGui::Checkbox("Enable Motion Blur", &bEnableMotionBlur))
        RenderMgr::GetInst()->SetEnableMotionBlur(bEnableMotionBlur);

    ImGui::Checkbox("Enable SSAO", (bool*)&g_Global.g_EnableSSAO);

    ImGui::Separator();

    bool bContentAutoLoad = EditorMgr::GetInst()->IsContentAutoLoad();
    if (ImGui::Checkbox("Content Auto Load", &bContentAutoLoad))
        EditorMgr::GetInst()->SetContentAutoLoad();

    ImGui::End();
}

void LevelEditor::render_Toolbar()
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 2));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(0, 0));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    auto& colors = ImGui::GetStyle().Colors;
    const auto& buttonHovered = colors[ImGuiCol_ButtonHovered];
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(buttonHovered.x, buttonHovered.y, buttonHovered.z, 0.5f));
    const auto& buttonActive = colors[ImGuiCol_ButtonActive];
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(buttonActive.x, buttonActive.y, buttonActive.z, 0.5f));

    ImGui_SetWindowClass(GetEditorType());
    ImGui::Begin("##toolbar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImVec4 tintColor = ImVec4(1, 1, 1, 1.f);
    ImVec4 BGColor = ImVec4(0, 0, 0, 0.f);
    float size = ImGui::GetWindowHeight() - 4.0f;

    // Translate, Rotate, Scale
    ImVec4 SelectedColor = ImVec4(0.67f, 0.46f, 0.18f, 1.f);
    if (ImGui::ImageButton((void*)m_translateButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor,
                           ImGuizmo::OPERATION::TRANSLATE == m_gizmoType ? SelectedColor : tintColor))
    {
        m_gizmoType = ImGuizmo::OPERATION::TRANSLATE;
    }
    ImGui::SameLine();
    if (ImGui::ImageButton((void*)m_rotateButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor,
                           ImGuizmo::OPERATION::ROTATE == m_gizmoType ? SelectedColor : tintColor))
    {
        m_gizmoType = ImGuizmo::OPERATION::ROTATE;
    }
    ImGui::SameLine();
    if (ImGui::ImageButton((void*)m_scaleButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor,
                           ImGuizmo::OPERATION::SCALE == m_gizmoType ? SelectedColor : tintColor))
    {
        m_gizmoType = ImGuizmo::OPERATION::SCALE;
    }
    ImGui::SameLine();

    // Gizmo Mode
    if (ImGuizmo::MODE::LOCAL == m_gizmoMode)
    {
        if (ImGui::ImageButton((void*)m_localButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
        {
            m_gizmoMode = ImGuizmo::MODE::WORLD;
        }
    }
    else
    {
        if (ImGui::ImageButton((void*)m_worldButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
        {
            m_gizmoMode = ImGuizmo::MODE::LOCAL;
        }
    }

    ImGui::SameLine();

    // Play, Simulate, Stop Button
    ImGui::SetCursorPosX((ImGui::GetWindowContentRegionMax().x * 0.5f) - (size * 0.5f));

    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    const LEVEL_STATE CurLevelState = pCurLevel->GetState();

    if (LEVEL_STATE::PLAY == CurLevelState || LEVEL_STATE::SIMULATE == CurLevelState)
    {
        if (ImGui::ImageButton((void*)m_pauseButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
        {
            ImGui::SetWindowFocus(NULL);
            GamePlayStatic::ChangeLevelState(pCurLevel, LEVEL_STATE::PAUSE);
        }

        ImGui::SameLine();

        if (ImGui::ImageButton((void*)m_stopButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
        {
            ImGui::SetWindowFocus(NULL);
            GamePlayStatic::ChangeLevel(LevelSaveLoad::LoadLevel(pCurLevel->GetName()), LEVEL_STATE::STOP);
        }
    }
    else if (LEVEL_STATE::PAUSE == CurLevelState)
    {
        if (LevelMgr::GetInst()->GetCurrentLevel()->GetPrevState() == LEVEL_STATE::PLAY)
        {
            if (ImGui::ImageButton((void*)m_playButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
            {
                ImGui::SetWindowFocus(NULL);
                LevelSaveLoad::SaveLevel(pCurLevel, pCurLevel->GetName());
                GamePlayStatic::ChangeLevelState(pCurLevel, LEVEL_STATE::PLAY);
            }
        }
        else
        {
            if (ImGui::ImageButton((void*)m_simulateButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
            {
                ImGui::SetWindowFocus(NULL);
                LevelSaveLoad::SaveLevel(pCurLevel, pCurLevel->GetName());
                GamePlayStatic::ChangeLevelState(pCurLevel, LEVEL_STATE::SIMULATE);
            }
        }

        ImGui::SameLine();

        if (ImGui::ImageButton((void*)m_stepButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
        {
            ImGui::SetWindowFocus(NULL);
            pCurLevel->Step();
        }

        ImGui::SameLine();

        if (ImGui::ImageButton((void*)m_stopButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
        {
            ImGui::SetWindowFocus(NULL);
            GamePlayStatic::ChangeLevel(LevelSaveLoad::LoadLevel(pCurLevel->GetName()), LEVEL_STATE::STOP);
        }
    }
    else if (LEVEL_STATE::STOP == CurLevelState)
    {
        if (ImGui::ImageButton((void*)m_playButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
        {
            ImGui::SetWindowFocus(NULL);
            LevelSaveLoad::SaveLevel(pCurLevel, pCurLevel->GetName());
            GamePlayStatic::ChangeLevelState(pCurLevel, LEVEL_STATE::PLAY);
        }

        ImGui::SameLine();

        if (ImGui::ImageButton((void*)m_simulateButtonTex->GetSRV().Get(), ImVec2(size, size), ImVec2(0, 0), ImVec2(1, 1), 0, BGColor, tintColor))
        {
            ImGui::SetWindowFocus(NULL);
            LevelSaveLoad::SaveLevel(pCurLevel, pCurLevel->GetName());
            GamePlayStatic::ChangeLevelState(pCurLevel, LEVEL_STATE::SIMULATE);
        }
    }

    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
    ImGui::End();

    // Level Play/Stop shortcuts
    // start / stop
    if (KEY_TAP(KEY::F5))
    {
        if (LEVEL_STATE::PLAY == CurLevelState)
        {
            GamePlayStatic::ChangeLevel(LevelSaveLoad::LoadLevel(pCurLevel->GetName()), LEVEL_STATE::STOP);
        }
        else if (LEVEL_STATE::STOP == CurLevelState)
        {
            LevelSaveLoad::SaveLevel(pCurLevel, pCurLevel->GetName());
            GamePlayStatic::ChangeLevelState(pCurLevel, LEVEL_STATE::PLAY);
        }
    }
    // simulation start / stop
    else if (KEY_TAP(KEY::F6))
    {
        if (LEVEL_STATE::SIMULATE == CurLevelState)
        {
            GamePlayStatic::ChangeLevel(LevelSaveLoad::LoadLevel(pCurLevel->GetName()), LEVEL_STATE::STOP);
        }
        else if (LEVEL_STATE::STOP == CurLevelState)
        {
            LevelSaveLoad::SaveLevel(pCurLevel, pCurLevel->GetName());
            GamePlayStatic::ChangeLevelState(pCurLevel, LEVEL_STATE::SIMULATE);
        }
    }
    // pause
    else if (KEY_TAP(KEY::F7))
    {
        if (LEVEL_STATE::PLAY == CurLevelState || LEVEL_STATE::SIMULATE == CurLevelState)
        {
            GamePlayStatic::ChangeLevelState(pCurLevel, LEVEL_STATE::PAUSE);
        }
        else
        {
            GamePlayStatic::ChangeLevelState(pCurLevel, pCurLevel->GetPrevState());
        }
    }
    // Step
    else if (KEY_TAP(KEY::F8))
    {
        if (LEVEL_STATE::PAUSE == CurLevelState)
        {
            pCurLevel->Step();
        }
    }
}

void LevelEditor::render_Assets()
{
    ImGui_SetWindowClass(GetEditorType());
    ImGui::Begin("Assets", &m_bShowAssets);

    static ImGuiTextFilter filter;
    filter.Draw(ImGui_LabelPrefix("Filter").c_str());
    ImGui::Separator();

    for (UINT i = 0; i < (UINT)ASSET_TYPE::END; ++i)
    {
        const map<wstring, Ptr<Asset>>& mapAsset = AssetMgr::GetInst()->GetMapAsset((ASSET_TYPE)i);

        if (ImGui::TreeNodeEx(ASSET_TYPE_STRING[i], ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth |
                                                        ImGuiTreeNodeFlags_AllowItemOverlap | ImGuiTreeNodeFlags_FramePadding))
        {
            for (const auto& iter : mapAsset)
            {
                std::filesystem::path name = ToString(iter.second->GetName());
                string StringName = name.filename().string();
                string key = ToString(iter.first);

                if (!filter.PassFilter(StringName.c_str()))
                    continue;

                ImGui::TreeNodeEx(StringName.c_str(), ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_Bullet);

                // Drag & Drop
                if (ImGui::BeginDragDropSource())
                {
                    ImGui::Text("%s", key.c_str(), key.size());

                    ImGui::SetDragDropPayload("LEVEL_EDITOR_ASSETS", key.c_str(), key.size());
                    ImGui::EndDragDropSource();
                }

                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && ImGui::IsItemHovered(ImGuiHoveredFlags_None))
                {
                    switch ((ASSET_TYPE)i)
                    {
                    case ASSET_TYPE::MESH:
                        break;
                    case ASSET_TYPE::MESHDATA: {
                        Ptr<MeshData> pMeshData = dynamic_cast<MeshData*>(iter.second.Get());
                        ShowEditor(EDITOR_TYPE::MODEL, true);
                        EditorMgr::GetInst()->GetModelEditor()->SetModel(pMeshData);
                    }
                    break;
                    case ASSET_TYPE::PREFAB:
                        break;
                    case ASSET_TYPE::TEXTURE:
                        break;
                    case ASSET_TYPE::COMPUTE_SHADER:
                        break;
                    case ASSET_TYPE::GRAPHICS_SHADER:
                        break;
                    case ASSET_TYPE::MATERIAL: {
                        Ptr<Material> pMtrl = dynamic_cast<Material*>(iter.second.Get());
                        ShowEditor(EDITOR_TYPE::MATERIAL, true);
                        EditorMgr::GetInst()->GetMaterialEditor()->SetMaterial(pMtrl);
                    }
                    break;
                    case ASSET_TYPE::SOUND: {
                        Ptr<Sound> pSound = dynamic_cast<Sound*>(iter.second.Get());
                        ShowEditor(EDITOR_TYPE::SOUND, true);
                        EditorMgr::GetInst()->GetSoundEditor()->SetSound(pSound);
                    }
                    break;
                    case ASSET_TYPE::PHYSICS2D_MATERIAL: {
                        Ptr<Physics2DMaterial> pMtrl = dynamic_cast<Physics2DMaterial*>(iter.second.Get());
                        ShowEditor(EDITOR_TYPE::PHYSICS2D_MATERIAL, true);
                        EditorMgr::GetInst()->GetPhysics2DMaterialEditor()->SetMaterial(pMtrl);
                    }
                    break;
                    case ASSET_TYPE::PHYSIC_MATERIAL: {
                        Ptr<PhysicMaterial> pMtrl = dynamic_cast<PhysicMaterial*>(iter.second.Get());
                        ShowEditor(EDITOR_TYPE::PHYSIC_MATERIAL, true);
                        EditorMgr::GetInst()->GetPhysicMaterialEditor()->SetMaterial(pMtrl);
                    }
                    break;
                    }
                }

                // Tooltip
                if (ImGui::IsItemHovered() && ASSET_TYPE::TEXTURE == (ASSET_TYPE)i)
                {
                    if (ImGui::BeginItemTooltip())
                    {
                        Ptr<Texture> HoveredTex = (Texture*)iter.second.Get();
                        ImGui::Text(ToString(HoveredTex->GetName()).c_str());
                        ImGui::Text("Texture Width : %d", HoveredTex->GetWidth());
                        ImGui::Text("Texture Height : %d", HoveredTex->GetHeight());
                        ImGui::Image(((Texture*)HoveredTex.Get())->GetSRV().Get(), ImVec2(100, 100));
                        ImGui::EndTooltip();
                    }
                }
            }

            ImGui::TreePop();
        }
    }

    ImGui::End();
}

void LevelEditor::CreateAssetModal()
{
    if (ASSET_TYPE::END == m_modalAssetType)
        return;

    string popupID = ASSET_TYPE_STRING[(UINT)m_modalAssetType];
    popupID += "##Create Asset";

    ImGui::SetNextWindowSize(ImVec2(17.f * popupID.size(), 125.f));
    if (ImGui::BeginPopupModal(popupID.c_str(), NULL, ImGuiWindowFlags_NoResize))
    {
        static char buffer[256];
        string InputTextStr = ASSET_TYPE_STRING[(UINT)m_modalAssetType];
        InputTextStr += " Name";
        ImGui::InputText(ImGui_LabelPrefix(InputTextStr.c_str(), 0.65f).c_str(), buffer, sizeof(buffer));

        if (ImGui::Button("Create", ImVec2(120, 0)))
        {
            switch (m_modalAssetType)
            {
            case ASSET_TYPE::MATERIAL: {
                Ptr<Material> pMtrl = new Material(false);
                wstring name = L"material/" + ToWstring(buffer) + L".mtrl";
                pMtrl->SetName(name);
                AssetMgr::GetInst()->AddAsset(name, pMtrl);
                pMtrl->Save(name);
            }
            break;
            case ASSET_TYPE::PHYSICS2D_MATERIAL: {
                Ptr<Physics2DMaterial> pMtrl = new Physics2DMaterial(false);
                wstring name = L"physics2Dmaterial/" + ToWstring(buffer) + L".physic2Dmtrl";
                pMtrl->SetName(name);
                AssetMgr::GetInst()->AddAsset(name, pMtrl);
                pMtrl->Save(name);
            }
            break;
            case ASSET_TYPE::PHYSIC_MATERIAL: {
                Ptr<PhysicMaterial> pMtrl = new PhysicMaterial(false);
                wstring name = L"physicMaterial/" + ToWstring(buffer) + L".physicMaterial";
                pMtrl->SetName(name);
                AssetMgr::GetInst()->AddAsset(name, pMtrl);
                pMtrl->Save(name);
            }
            break;
            }

            memset(buffer, 0, sizeof(buffer));
            m_modalAssetType = ASSET_TYPE::END;
        }

        ImGui::SetItemDefaultFocus();

        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(120, 0)))
        {
            memset(buffer, 0, sizeof(buffer));
            m_modalAssetType = ASSET_TYPE::END;
        }

        ImGui::EndPopup();
    }
}

void LevelEditor::render_Viewport()
{
    ImGui_SetWindowClass(GetEditorType());
    ImGui::Begin("Level ViewPort##LevelEditor");

    // RT Copy
    RenderMgr::GetInst()->CopyRTTexToRTCopyTex();

    // record viewport-local mouse position
    ImVec2 viewportPos = ImGui::GetCursorScreenPos();
    EditorMgr::GetInst()->SetViewportMousePos(Vec2(ImGui::GetIO().MousePos.x - viewportPos.x, ImGui::GetIO().MousePos.y - viewportPos.y));

    // focus / hover state
    m_viewportFocused = ImGui::IsWindowFocused();
    m_viewportHovered = ImGui::IsWindowHovered();

    // record viewport size
    ImVec2 viewportSize = ImGui::GetContentRegionAvail();
    EditorMgr::GetInst()->SetViewportSize(Vec2(viewportSize.x, viewportSize.y));

    // render
    Ptr<Texture> pCopyTex = RenderMgr::GetInst()->GetRTCopyTex();
    ImGui::Image((void*)pCopyTex->GetSRV().Get(), viewportSize);

    // ImGuizmo
    if (m_bEnableGizmo)
        render_ImGuizmo();

    // Drag & Drop
    if (ImGui::BeginDragDropTarget())
    {
        // Content Browser
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
        {
            string name = (char*)payload->Data;
            name.resize(payload->DataSize);
            std::filesystem::path fileNameStr = name;

            // load level
            if (fileNameStr.extension() == LevelSaveLoad::GetLevelExtension())
            {
                Level* pLoadedLevel = LevelSaveLoad::LoadLevel(fileNameStr.filename().wstring());

                if (nullptr != pLoadedLevel)
                    GamePlayStatic::ChangeLevel(pLoadedLevel, LEVEL_STATE::STOP);
            }

            GameObject* pObj = nullptr;

            // Prefab
            if (L".pref" == fileNameStr.extension())
            {
                Ptr<Prefab> pPrefab = AssetMgr::GetInst()->Load<Prefab>(fileNameStr, fileNameStr);
                pObj = pPrefab->Instantiate();
            }
            else if (L".mdat" == fileNameStr.extension())
            {
                Ptr<MeshData> pMeshData = AssetMgr::GetInst()->Load<MeshData>(fileNameStr, fileNameStr);
                pObj = pMeshData->Instantiate();
            }

            if (nullptr != pObj)
            {
                // spawn in front of the camera
                Camera* pCam = RenderMgr::GetInst()->GetMainCamera();
                Vec3 pos = pCam->GetTransform()->GetWorldPos();
                Vec3 dir = pCam->GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
                pos += dir.Normalize() * 5.f * PhysicsMgr::GetInst()->GetPPM();
                pObj->GetTransform()->SetLocalPos(pos);

                GamePlayStatic::SpawnGameObject(pObj, pObj->GetLayerIdx());
            }
        }

        // Assets
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
        {
            string AssetStr = (char*)payload->Data;
            AssetStr.resize(payload->DataSize);
            std::filesystem::path AssetPath = AssetStr;

            GameObject* pObj = nullptr;

            // Prefab
            if (L".pref" == AssetPath.extension())
            {
                Ptr<Prefab> pPrefab = AssetMgr::GetInst()->Load<Prefab>(AssetPath, AssetPath);
                pObj = pPrefab->Instantiate();
            }
            else if (L".mdat" == AssetPath.extension())
            {
                Ptr<MeshData> pMeshData = AssetMgr::GetInst()->Load<MeshData>(AssetPath, AssetPath);
                pObj = pMeshData->Instantiate();
            }

            if (nullptr != pObj)
            {
                // spawn in front of the camera
                Camera* pCam = RenderMgr::GetInst()->GetMainCamera();
                Vec3 pos = pCam->GetTransform()->GetWorldPos();
                Vec3 dir = pCam->GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
                pos += dir.Normalize() * 5.f * PhysicsMgr::GetInst()->GetPPM();
                pObj->GetTransform()->SetLocalPos(pos);

                GamePlayStatic::SpawnGameObject(pObj, pObj->GetLayerIdx());
            }
        }

        ImGui::EndDragDropTarget();
    }

    ImGui::End();
}

void LevelEditor::render_ImGuizmo()
{
    GameObject* pSelectedObj = EditorMgr::GetInst()->GetSelectedObject();
    if (nullptr == pSelectedObj || -1 == pSelectedObj->GetLayerIdx())
        return;

    Camera* pCam = RenderMgr::GetInst()->GetMainCamera();

    if (nullptr == pCam)
        return;

    if (!KEY_PRESSED(KEY::RBTN))
    {
        // hotkeys to switch gizmo type while an object is selected
        if (KEY_TAP(KEY::Q))
            m_gizmoType = (ImGuizmo::OPERATION)0;
        else if (KEY_TAP(KEY::W))
            m_gizmoType = ImGuizmo::OPERATION::TRANSLATE;
        else if (KEY_TAP(KEY::E))
            m_gizmoType = ImGuizmo::OPERATION::ROTATE;
        else if (KEY_TAP(KEY::R))
            m_gizmoType = ImGuizmo::OPERATION::SCALE;

        if (KEY_TAP(KEY::T))
        {
            m_gizmoMode == ImGuizmo::MODE::LOCAL ? m_gizmoMode = ImGuizmo::MODE::WORLD : m_gizmoMode = ImGuizmo::MODE::LOCAL;
        }
    }

    ImGuizmo::SetOrthographic(pCam->GetProjType() == PROJ_TYPE::ORTHOGRAPHIC ? true : false);

    ImGuizmo::SetDrawlist(ImGui::GetCurrentWindow()->DrawList);
    float windowWidth = (float)ImGui::GetWindowWidth();
    float windowHeight = (float)ImGui::GetWindowHeight();
    ImGuizmo::SetRect(ImGui::GetWindowPos().x, ImGui::GetWindowPos().y, windowWidth, windowHeight);

    Matrix CamView = pCam->GetViewMat();
    Matrix CamProj = pCam->GetProjMat();

    // transform
    Transform* pTr = pSelectedObj->GetTransform();
    Matrix WorldMat = pTr->GetWorldMat();

    // Snapping
    bool snap = KEY_PRESSED(KEY::LCTRL);

    float snapValue = 0.f;
    if (m_gizmoType == ImGuizmo::OPERATION::TRANSLATE)
        snapValue = 10.f;
    else if (m_gizmoType == ImGuizmo::OPERATION::ROTATE)
        snapValue = 15.f;
    else if (m_gizmoType == ImGuizmo::OPERATION::SCALE)
        snapValue = 1.f;

    float snapValues[3] = {snapValue, snapValue, snapValue};

    ImGuizmo::Manipulate(*CamView.m, *CamProj.m, m_gizmoType, m_gizmoMode, *WorldMat.m, nullptr, snap ? snapValues : nullptr);

    if (ImGuizmo::IsUsing())
    {
        Matrix originWorldMat = pTr->GetWorldMat();

        // if a parent exists, cancel out the parent transform
        if (nullptr != pTr->GetOwner()->GetParent())
        {
            Matrix InvTransformationMat = pTr->GetTransformationMat().Invert();

            WorldMat *= InvTransformationMat;
            originWorldMat *= InvTransformationMat;
        }

        // decompose gizmo-applied and original world matrices into SRT
        Vec3 Translation, Rotation, Scale;
        ImGuizmo::DecomposeMatrixToComponents(*WorldMat.m, Translation, Rotation, Scale);

        Vec3 OriginTranslation, OriginRotation, OriginScale;
        ImGuizmo::DecomposeMatrixToComponents(*originWorldMat.m, OriginTranslation, OriginRotation, OriginScale);

        // delta produced by ImGuizmo manipulation
        Vec3 vPosOffset = OriginTranslation - Translation;
        Vec3 vRotOffset = OriginRotation - Rotation;
        vRotOffset.ToRadian();
        Vec3 vScaleOffset = OriginScale - Scale;

        // apply delta in local space due to parent/child hierarchy
        pTr->SetLocalPos(pTr->GetLocalPos() - vPosOffset);
        pTr->SetLocalRotation(pTr->GetLocalRotation() - vRotOffset);
        pTr->SetLocalScale(pTr->GetLocalScale() - vScaleOffset);
    }
}

void LevelEditor::render_Physics2DMgr()
{
    ImGui_SetWindowClass(GetEditorType());
    if (!ImGui::Begin("Physics2D Manager##LevelEditor", &m_bShowPhysics2DMgr))
    {
        ImGui::End();
        return;
    }

    Vec2 Gravity = Physics2DMgr::GetInst()->GetGravity();
    if (ImGui::DragFloat2(ImGui_LabelPrefix("Gravity").c_str(), &Gravity.x, 0.01f))
        Physics2DMgr::GetInst()->SetGravity(Gravity);

    float PPM = Physics2DMgr::GetInst()->GetPPM();
    if (ImGui::DragFloat(ImGui_LabelPrefix("Pixel Per Meter").c_str(), &PPM, 1.f, 0.0f, D3D11_FLOAT32_MAX))
        Physics2DMgr::GetInst()->SetPPM(PPM);

    ImGui::Separator();

    if (ImGui::Button("All Layer Enable"))
        Physics2DMgr::GetInst()->EnableAllLayer();

    ImGui::SameLine();

    if (ImGui::Button("All Layer Disable"))
        Physics2DMgr::GetInst()->DisableAllLayer();

    string column_names[LAYER_MAX + 1] = {"Layers"};
    for (int i = 1; i <= LAYER_MAX; i++)
    {
        const wstring& LayerName = LevelMgr::GetInst()->GetCurrentLevel()->GetLayer(i - 1)->GetName();
        column_names[i] = ToString(LayerName);
    }

    const int columns_count = LAYER_MAX + 1; // columns 0 is Layer Name

    static bool bools[columns_count * LAYER_MAX] = {}; // Dummy storage selection storage
    for (UINT iRow = 0; iRow < LAYER_MAX; ++iRow)
    {
        for (UINT iCol = iRow; iCol < LAYER_MAX; ++iCol)
        {
            if (Physics2DMgr::GetInst()->GetCollisionLayer(iRow) & (1 << iCol))
            {
                bools[iRow * columns_count + iCol + 1] = true;
            }
            else
            {
                bools[iRow * columns_count + iCol + 1] = false;
            }
        }
    }

    static ImGuiTableFlags table_flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                                         ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Hideable |
                                         ImGuiTableFlags_HighlightHoveredColumn;

    if (ImGui::BeginTable("Collision Matrix##Physics2DMgr", columns_count, table_flags, ImGui::GetContentRegionAvail()))
    {
        ImGui::TableSetupColumn(column_names[0].c_str(), ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_NoReorder);
        for (int n = columns_count - 1; n >= 1; n--)
            ImGui::TableSetupColumn(column_names[n].c_str(), ImGuiTableColumnFlags_AngledHeader | ImGuiTableColumnFlags_WidthFixed);

        ImGui::TableAngledHeadersRow(); // Draw angled headers for all columns with the
                                        // ImGuiTableColumnFlags_AngledHeader flag.
        ImGui::TableHeadersRow();       // Draw remaining headers and allow access to context-menu and other   functions.

        for (int row = 0; row < LAYER_MAX; row++)
        {
            ImGui::PushID(row);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::Text(column_names[row + 1].c_str());
            for (int column = columns_count - 1; column > row; column--)
                if (ImGui::TableSetColumnIndex(columns_count - column))
                {
                    ImGui::PushID(column);
                    if (ImGui::Checkbox("", &bools[row * columns_count + column]))
                        Physics2DMgr::GetInst()->LayerCheck(row, column - 1, bools[row * columns_count + column]);
                    ImGui::PopID();
                }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    ImGui::End();
}

void LevelEditor::render_PhysicsMgr()
{
    ImGui_SetWindowClass(GetEditorType());
    if (!ImGui::Begin("Physics Manager##LevelEditor", &m_bShowPhysicsMgr))
    {
        ImGui::End();
        return;
    }

    Vec3 Gravity = PhysicsMgr::GetInst()->GetGravity();
    if (ImGui::DragFloat3(ImGui_LabelPrefix("Gravity").c_str(), &Gravity.x, 0.01f))
        PhysicsMgr::GetInst()->SetGravity(Gravity);

    float PPM = PhysicsMgr::GetInst()->GetPPM();
    if (ImGui::DragFloat(ImGui_LabelPrefix("Pixel Per Meter").c_str(), &PPM, 1.f, 0.0f, D3D11_FLOAT32_MAX))
        PhysicsMgr::GetInst()->SetPPM(PPM);

    ImGui::Separator();

    if (ImGui::Button("All Layer Enable"))
        PhysicsMgr::GetInst()->EnableAllLayer();

    ImGui::SameLine();

    if (ImGui::Button("All Layer Disable"))
        PhysicsMgr::GetInst()->DisableAllLayer();

    string column_names[LAYER_MAX + 1] = {"Layers"};
    for (int i = 1; i <= LAYER_MAX; i++)
    {
        const wstring& LayerName = LevelMgr::GetInst()->GetCurrentLevel()->GetLayer(i - 1)->GetName();
        column_names[i] = ToString(LayerName);
    }

    const int columns_count = LAYER_MAX + 1; // columns 0 is Layer Name

    static bool bools[columns_count * LAYER_MAX] = {}; // Dummy storage selection storage
    for (UINT iRow = 0; iRow < LAYER_MAX; ++iRow)
    {
        for (UINT iCol = iRow; iCol < LAYER_MAX; ++iCol)
        {
            if (PhysicsMgr::GetInst()->GetCollisionLayer(iRow) & (1 << iCol))
            {
                bools[iRow * columns_count + iCol + 1] = true;
            }
            else
            {
                bools[iRow * columns_count + iCol + 1] = false;
            }
        }
    }

    static ImGuiTableFlags table_flags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                                         ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Hideable |
                                         ImGuiTableFlags_HighlightHoveredColumn;

    if (ImGui::BeginTable("Collision Matrix##Physics2DMgr", columns_count, table_flags, ImGui::GetContentRegionAvail()))
    {
        ImGui::TableSetupColumn(column_names[0].c_str(), ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_NoReorder);
        for (int n = columns_count - 1; n >= 1; n--)
            ImGui::TableSetupColumn(column_names[n].c_str(), ImGuiTableColumnFlags_AngledHeader | ImGuiTableColumnFlags_WidthFixed);

        ImGui::TableAngledHeadersRow(); // Draw angled headers for all columns with the
                                        // ImGuiTableColumnFlags_AngledHeader flag.
        ImGui::TableHeadersRow();       // Draw remaining headers and allow access to context-menu and other   functions.

        for (int row = 0; row < LAYER_MAX; row++)
        {
            ImGui::PushID(row);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::Text(column_names[row + 1].c_str());
            for (int column = columns_count - 1; column > row; column--)
                if (ImGui::TableSetColumnIndex(columns_count - column))
                {
                    ImGui::PushID(column);
                    if (ImGui::Checkbox("", &bools[row * columns_count + column]))
                        PhysicsMgr::GetInst()->LayerCheck(row, column - 1, bools[row * columns_count + column]);
                    ImGui::PopID();
                }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    ImGui::End();
}

void LevelEditor::render_TagsAndLayers()
{
    ImGui_SetWindowClass(GetEditorType());
    if (!ImGui::Begin("Tags & Layers##LevelEditor", &m_bShowTagsAndLayers))
    {
        ImGui::End();
        return;
    }

    // Tags
    if (ImGui::TreeNodeEx("Tags##LevelEditor", 0, "Tags"))
    {

        ImGui::TreePop();
    }

    // Layers
    if (ImGui::TreeNodeEx("Layers##LevelEditor", 0, "Layers"))
    {
        Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
        for (UINT i = 0; i < LAYER_MAX; i++)
        {
            Layer* pCurLayer = pCurLevel->GetLayer(i);

            char buffer[256];
            memset(buffer, 0, sizeof(buffer));
            string LayerName = ToString(pCurLayer->GetName());
            strcpy_s(buffer, sizeof(buffer), LayerName.c_str());

            string label = "User Layer ";
            label += std::to_string(i);
            if (ImGui::InputText(ImGui_LabelPrefix(label.c_str()).c_str(), buffer, sizeof(buffer)))
            {
                pCurLayer->SetName(ToWstring(buffer));
            }
        }

        ImGui::TreePop();
    }

    ImGui::End();
}

void LevelEditor::render_MRT()
{
    ImGui_SetWindowClass(GetEditorType());
    if (!ImGui::Begin("Multi Render Target##LevelEditor", &m_bShowMRT))
    {
        ImGui::End();
        return;
    }

    MRT* pMRT = RenderMgr::GetInst()->GetMRT(MRT_TYPE::DEFERRED);

    for (UINT i = 0; i < 8; i++)
    {
        Ptr<Texture> pTex = pMRT->GetRenderTargetTex(i);
        if (nullptr == pTex)
            continue;

        ImGui::Columns(2);
        ImGui::SetColumnWidth(0, 250);
        ImGui::Spacing();
        ImGui::Dummy(ImVec2(0.f, 75.f));
        ImGui::Text(ToString(pTex->GetKey()).c_str());
        ImGui::NextColumn();

        ImGui::Image((void*)pTex->GetSRV().Get(), ImVec2(200.f, 200.f), ImVec2(0, 0), ImVec2(1, 1), ImVec4(1, 1, 1, 1), ImVec4(1, 1, 1, 1));

        ImGui::Columns(1);
    }

    Ptr<Texture> pDSTex = pMRT->GetDepthStencilTex();
    if (nullptr != pDSTex)
    {
        ImGui::Columns(2);
        ImGui::SetColumnWidth(0, 250);
        ImGui::Spacing();
        ImGui::Dummy(ImVec2(0.f, 75.f));
        ImGui::Text(ToString(pDSTex->GetKey()).c_str());
        ImGui::NextColumn();

        ImGui::Image((void*)pDSTex->GetSRV().Get(), ImVec2(200.f, 200.f), ImVec2(0, 0), ImVec2(1, 1), ImVec4(1, 1, 1, 1), ImVec4(1, 1, 1, 1));

        ImGui::Columns(1);
    }

    Ptr<Texture> pLightTex = AssetMgr::GetInst()->FindAsset<Texture>(L"LightRadianceTargetTex");
    if (nullptr != pLightTex)
    {
        ImGui::Columns(2);
        ImGui::SetColumnWidth(0, 250);
        ImGui::Spacing();
        ImGui::Dummy(ImVec2(0.f, 75.f));
        ImGui::Text(ToString(pLightTex->GetKey()).c_str());
        ImGui::NextColumn();

        ImGui::Image((void*)pLightTex->GetSRV().Get(), ImVec2(200.f, 200.f), ImVec2(0, 0), ImVec2(1, 1), ImVec4(1, 1, 1, 1), ImVec4(1, 1, 1, 1));

        ImGui::Columns(1);
    }

    ImGui::End();
}

void LevelEditor::render_SSAO()
{
    ImGui_SetWindowClass(GetEditorType());
    if (!ImGui::Begin("SSAO##LevelEditor", &m_bShowSSAO))
    {
        ImGui::End();
        return;
    }

    MRT* pMRT = RenderMgr::GetInst()->GetMRT(MRT_TYPE::SSAO);

    Ptr<Texture> pTex = pMRT->GetRenderTargetTex(0);
    if (nullptr != pTex)
    {
        ImGui::Image((void*)pTex->GetSRV().Get(), ImGui::GetContentRegionAvail());
    }

    ImGui::End();
}

void LevelEditor::render_CamPreview()
{
    GameObject* SelectedObj = EditorMgr::GetInst()->GetSelectedObject();
    if (nullptr == SelectedObj || nullptr == SelectedObj->GetCamera() || LevelMgr::GetInst()->GetCurrentLevel()->GetState() == LEVEL_STATE::PLAY)
        return;

    ImGui_SetWindowClass(GetEditorType());
    string Name = ToString(SelectedObj->GetName());
    Name += "##LevelEditor";
    ImGui::Begin(Name.c_str(), NULL, ImGuiWindowFlags_NoDocking);

    Ptr<Texture> pCameraPreviewTex = RenderMgr::GetInst()->GetCameraPreviewTex();
    ImGui::Image((void*)pCameraPreviewTex->GetSRV().Get(), ImGui::GetContentRegionAvail());

    ImGui::End();
}

} // namespace forest
