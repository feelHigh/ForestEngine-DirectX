#include "pch.h"
#include "SpriteEditor.h"
#include "AssetMgr.h"

#include "KeyMgr.h"
#include "TimeMgr.h"


namespace forest
{
SpriteEditor::SpriteEditor()
    : Editor(EDITOR_TYPE::SPRITE)
    , m_pTex()
    , m_sprites{}
    , m_dragRect()
    , m_viewportOffset()
    , m_viewportScale(1.f)
    , m_lineCheckFlag(0)
    , m_pAnim(nullptr)
    , m_animFPS(12)
    , m_bAnimPlay(true)
    , m_vAnimBackGround{}
    , m_vGlobalOffset{}
    , m_cellWidth(0)
    , m_cellHeight(0)
    , m_bEmptyAutoErase(true)

{
}

SpriteEditor::~SpriteEditor()
{
    if (nullptr != m_pAnim)
    {
        delete m_pAnim;
        m_pAnim = nullptr;
    }
}

void SpriteEditor::init()
{
}

void SpriteEditor::render()
{
    ImGui_SetWindowClass(GetEditorType());
    DrawViewport();

    ImGui_SetWindowClass(GetEditorType());
    DrawDetails();

    ImGui_SetWindowClass(GetEditorType());
    DrawSpriteList();

    ImGui_SetWindowClass(GetEditorType());
    DrawAnimationViewport();

    ImGui_SetWindowClass(GetEditorType());
    DrawAnimationList();
}

void SpriteEditor::DrawViewport()
{
    ImGui::Begin("Viewprot##SpriteEditor");

    static bool opt_enable_grid = true;
    static bool Adding_Rect = false;

    ImGui::Checkbox("Enable grid", &opt_enable_grid);

    ImGui::SameLine();
    if (ImGui_AlignButton("Viewport Reset", 1.f))
    {
        m_viewportOffset = Vec2();
        m_viewportScale = 1.f;
    }

    ImVec2 canvas_p0 = ImGui::GetCursorScreenPos();
    ImVec2 canvas_sz = ImGui::GetContentRegionAvail();
    if (canvas_sz.x < 50.0f)
        canvas_sz.x = 50.0f;
    if (canvas_sz.y < 50.0f)
        canvas_sz.y = 50.0f;
    ImVec2 canvas_p1 = canvas_p0 + canvas_sz;

    // Draw border and background color
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(canvas_p0, canvas_p1, IM_COL32(50, 50, 50, 255));

    // This will catch our interactions
    ImGui::InvisibleButton("canvas", canvas_sz,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight); // Held
    const ImVec2 origin = canvas_p0 + m_viewportOffset;
    const ImVec2 mouse_pos_in_canvas = io.MousePos - origin;

    /// -----------1------------
    /// |                      |
    /// |                      |
    /// |                      |
    /// |                      |
    /// |                      |
    /// 8      Line Check      2
    /// |                      |
    /// |                      |
    /// |                      |
    /// |                      |
    /// |                      |
    /// -----------4------------

    for (int i = 0; i < m_sprites.Size; i++)
    {
        // Sprite Line Check
        if (ImGui::IsItemHovered())
        {
            ImVec2 mouse_pos = mouse_pos_in_canvas / m_viewportScale;
            ImVec2 LeftDistVec = ImLineClosestPoint(m_sprites[i].Rect.GetTL(), m_sprites[i].Rect.GetBL(), mouse_pos) - mouse_pos;
            ImVec2 RightDistVec = ImLineClosestPoint(m_sprites[i].Rect.GetTR(), m_sprites[i].Rect.GetBR(), mouse_pos) - mouse_pos;
            ImVec2 TopDistVec = ImLineClosestPoint(m_sprites[i].Rect.GetTL(), m_sprites[i].Rect.GetTR(), mouse_pos) - mouse_pos;
            ImVec2 BottomDistVec = ImLineClosestPoint(m_sprites[i].Rect.GetBL(), m_sprites[i].Rect.GetBR(), mouse_pos) - mouse_pos;

            float LeftDistSquare = (LeftDistVec.x * LeftDistVec.x) + (LeftDistVec.y * LeftDistVec.y);
            float RightDist = (RightDistVec.x * RightDistVec.x) + (RightDistVec.y * RightDistVec.y);
            float TopDist = (TopDistVec.x * TopDistVec.x) + (TopDistVec.y * TopDistVec.y);
            float BottomDist = (BottomDistVec.x * BottomDistVec.x) + (BottomDistVec.y * BottomDistVec.y);

            float fDetectRange = 2.f;

            int LineFlag = 0;

            if (TopDist <= fDetectRange * fDetectRange)
            {
                LineFlag |= 1 << 0; // 1
            }
            if (RightDist <= fDetectRange * fDetectRange)
            {
                LineFlag |= 1 << 1; // 2
            }
            if (BottomDist <= fDetectRange * fDetectRange)
            {
                LineFlag |= 1 << 2; // 4
            }
            if (LeftDistSquare <= fDetectRange * fDetectRange)
            {
                LineFlag |= 1 << 3; // 8
            }

            int Top = 1;
            int Right = 2;
            int Bottom = 4;
            int Left = 8;

            // Mouse Cursor
            if (Left + Bottom == LineFlag || Right + Top == LineFlag)
            {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNESW); // ⤢
            }
            else if (Left + Top == LineFlag || Right + Bottom == LineFlag)
            {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNWSE); // ⤡
            }
            else if (Top == LineFlag || Bottom == LineFlag)
            {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS); // ⭥
            }
            else if (Left == LineFlag || Right == LineFlag)
            {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW); // ↔
            }

            // Left-clicked on a sprite border
            if (0 != LineFlag && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                m_lineCheckFlag = LineFlag;

                if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl))
                {
                    m_sprites[i].bViewport_Selected = true;
                }
                else
                {
                    for (int j = 0; j < m_sprites.Size; j++)
                        m_sprites[j].bViewport_Selected = false;

                    m_sprites[i].bViewport_Selected = true;
                }

                break;
            }

            // Left click inside a sprite rect
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && m_sprites[i].Rect.Contains(mouse_pos))
            {
                // Multi-select only while Ctrl is held
                if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl))
                {
                    m_sprites[i].bViewport_Selected = true;
                }
                else
                {
                    for (int j = 0; j < m_sprites.Size; j++)
                        m_sprites[j].bViewport_Selected = false;

                    m_sprites[i].bViewport_Selected = true;
                }

                break;
            }
        }
    }

    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
    {
        for (int i = 0; i < m_sprites.Size; i++)
        {
            if (!m_sprites[i].bViewport_Selected)
                continue;

            // Ensure Min <= Max
            if (m_sprites[i].Rect.Max.x < m_sprites[i].Rect.Min.x)
                std::swap(m_sprites[i].Rect.Min.x, m_sprites[i].Rect.Max.x);
            if (m_sprites[i].Rect.Max.y < m_sprites[i].Rect.Min.y)
                std::swap(m_sprites[i].Rect.Min.y, m_sprites[i].Rect.Max.y);
        }

        m_lineCheckFlag = 0;
    }

    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
    {
        for (int i = 0; i < m_sprites.Size; i++)
        {
            // Resize when dragging a border
            if (0 != m_sprites[i].bViewport_Selected && 0 != m_lineCheckFlag)
            {
                if ((1 << 0) & m_lineCheckFlag) // Top 1
                {
                    m_sprites[i].Rect.Min.y += io.MouseDelta.y / m_viewportScale;
                }
                if ((1 << 1) & m_lineCheckFlag) // Right 2
                {
                    m_sprites[i].Rect.Max.x += io.MouseDelta.x / m_viewportScale;
                }
                if ((1 << 2) & m_lineCheckFlag) // Bottom 4
                {
                    m_sprites[i].Rect.Max.y += io.MouseDelta.y / m_viewportScale;
                }
                if ((1 << 3) & m_lineCheckFlag) // Left 8
                {
                    m_sprites[i].Rect.Min.x += io.MouseDelta.x / m_viewportScale;
                }

                // Compensate sprite movement during right-drag pan
                if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Right))
                {
                    if ((1 << 0) & m_lineCheckFlag) // Top 1
                    {
                        m_sprites[i].Rect.Min.y -= io.MouseDelta.y / m_viewportScale;
                    }
                    if ((1 << 1) & m_lineCheckFlag) // Right 2
                    {
                        m_sprites[i].Rect.Max.x -= io.MouseDelta.x / m_viewportScale;
                    }
                    if ((1 << 2) & m_lineCheckFlag) // Bottom 4
                    {
                        m_sprites[i].Rect.Max.y -= io.MouseDelta.y / m_viewportScale;
                    }
                    if ((1 << 3) & m_lineCheckFlag) // Left 8
                    {
                        m_sprites[i].Rect.Min.x -= io.MouseDelta.x / m_viewportScale;
                    }
                }
            }
            // Move entire rect when dragging inside it
            else if (0 != m_sprites[i].bViewport_Selected)
            {
                m_sprites[i].Rect.Min += io.MouseDelta / m_viewportScale;
                m_sprites[i].Rect.Max += io.MouseDelta / m_viewportScale;
            }
        }
    }

    // Add first and second point
    if (ImGui::IsItemHovered() && !Adding_Rect && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && 0 == m_lineCheckFlag)
    {
        bool bDirtyFlag = false;

        // Only create a new sprite when click is outside any selected sprite
        for (int i = 0; i < m_sprites.Size; i++)
        {
            if (m_sprites[i].bViewport_Selected && m_sprites[i].Rect.Contains(mouse_pos_in_canvas / m_viewportScale))
            {
                bDirtyFlag = true;
                break;
            }
        }

        if (!bDirtyFlag)
        {
            // Clear previous selection
            for (int i = 0; i < m_sprites.Size; i++)
            {
                m_sprites[i].bViewport_Selected = false;
            }

            m_dragRect.Min = mouse_pos_in_canvas / m_viewportScale;
            m_dragRect.Max = mouse_pos_in_canvas / m_viewportScale;

            Adding_Rect = true;
        }
    }

    if (Adding_Rect)
    {
        m_dragRect.Max = mouse_pos_in_canvas / m_viewportScale;
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            Adding_Rect = false;

            // Ensure Min <= Max
            if (m_dragRect.Max.x < m_dragRect.Min.x)
                std::swap(m_dragRect.Min.x, m_dragRect.Max.x);
            if (m_dragRect.Max.y < m_dragRect.Min.y)
                std::swap(m_dragRect.Min.y, m_dragRect.Max.y);

            // Only create the sprite if the drag rect is large enough
            if (m_dragRect.GetArea() > 5.f)
            {
                tSprite sprite;
                sprite.Rect = m_dragRect;
                sprite.bViewport_Selected = false;
                sprite.bSpriteList_Selected = false;
                m_sprites.push_back(sprite);
            }
        }
    }

    // Right-drag to pan the viewport
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Right))
    {
        m_viewportOffset.x += io.MouseDelta.x;
        m_viewportOffset.y += io.MouseDelta.y;
    }

    // Context menu (under default mouse threshold)
    ImVec2 drag_delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Right);
    if (drag_delta.x == 0.0f && drag_delta.y == 0.0f)
        ImGui::OpenPopupOnItemClick("context", ImGuiPopupFlags_MouseButtonRight);

    if (ImGui::BeginPopup("context"))
    {
        if (Adding_Rect)
            m_sprites.resize(m_sprites.size() - 1);
        Adding_Rect = false;

        if (ImGui::MenuItem("Selete all Sprites", NULL, false, m_sprites.Size > 0))
        {
            for (int i = 0; i < m_sprites.Size; i++)
            {
                m_sprites[i].bViewport_Selected = true;
            }
        }
        if (ImGui::MenuItem("Create Animation", NULL, false, m_sprites.Size > 0))
        {
            if (nullptr != m_pAnim)
                delete m_pAnim;

            m_pAnim = new Anim2D;
            m_pAnim->m_atlasTex = m_pTex;

            for (int i = 0; i < m_sprites.Size; i++)
            {
                ImVec2 vTextureSize = ImVec2((float)m_pTex->GetWidth(), (float)m_pTex->GetHeight());

                if (m_sprites[i].bViewport_Selected)
                {
                    tAnim2DFrm AnimData;

                    // Convert to UV coordinates
                    AnimData.vLeftTop = m_sprites[i].Rect.GetTL() / vTextureSize;
                    AnimData.vSlice = m_sprites[i].Rect.GetSize() / vTextureSize;
                    AnimData.vOffset = Vec2(0.f, 0.f);
                    AnimData.vBackground = Vec2(0.f, 0.f);
                    AnimData.Duration = 1.f / m_animFPS;

                    m_pAnim->m_vecFrm.push_back(AnimData);
                }
            }

            // Discard the animation if no sprite was selected
            if (m_pAnim->m_vecFrm.empty())
            {
                delete m_pAnim;
                m_pAnim = nullptr;
            }
        }

        if (ImGui::MenuItem("Align Selected Sprites", NULL, false, m_sprites.Size > 0))
        {
            ImVector<tSprite>::iterator iter = m_sprites.begin();

            for (; iter != m_sprites.end();)
            {
                // Remove the original sprite when alignment succeeds
                if ((*iter).bViewport_Selected)
                {
                    if (AlignSprite(*iter))
                    {
                        iter = m_sprites.erase(iter);
                    }
                    else
                    {
                        iter++;
                    }
                }
                else
                {
                    iter++;
                }
            }
        }

        ImGui::Separator();

        if (ImGui::MenuItem("Delete Selected Sprites", NULL, false, m_sprites.Size > 0))
        {
            ImVector<tSprite>::iterator iter = m_sprites.begin();

            for (; iter != m_sprites.end();)
            {
                if ((*iter).bViewport_Selected)
                {
                    iter = m_sprites.erase(iter);
                }
                else
                {
                    iter++;
                }
            }
        }

        if (ImGui::MenuItem("Delete all Sprites", NULL, false, m_sprites.Size > 0))
        {
            m_sprites.clear();
        }

        ImGui::EndPopup();
    }

    // =================================
    // Rendering
    // =================================

    // Draw grid + all lines in the canvas
    draw_list->PushClipRect(canvas_p0, canvas_p1, true); // Clip rendering to canvas area
    if (opt_enable_grid)
    {
        const float GRID_STEP = 32.0f;

        for (float x = fmodf(m_viewportOffset.x, GRID_STEP * m_viewportScale); x < canvas_sz.x; x += GRID_STEP * m_viewportScale)
            draw_list->AddLine(ImVec2(canvas_p0.x + x, canvas_p0.y), ImVec2(canvas_p0.x + x, canvas_p1.y), IM_COL32(200, 200, 200, 40));
        for (float y = fmodf(m_viewportOffset.y, GRID_STEP * m_viewportScale); y < canvas_sz.y; y += GRID_STEP * m_viewportScale)
            draw_list->AddLine(ImVec2(canvas_p0.x, canvas_p0.y + y), ImVec2(canvas_p1.x, canvas_p0.y + y), IM_COL32(200, 200, 200, 40));
    }

    // Texture Render
    if (nullptr != m_pTex.Get())
    {
        ImVec2 TexSize = ImVec2((float)m_pTex->GetWidth(), (float)m_pTex->GetHeight());

        draw_list->AddImage((void*)m_pTex->GetSRV().Get(), origin, origin + TexSize * m_viewportScale);
        draw_list->AddRect(origin, origin + TexSize * m_viewportScale, IM_COL32(255, 255, 255, 255));
    }

    // Sprites Render
    for (int n = 0; n < m_sprites.Size; n++)
    {
        ImVec2 min = origin + (m_sprites[n].Rect.Min * m_viewportScale);
        ImVec2 max = origin + (m_sprites[n].Rect.Max * m_viewportScale);

        if (m_sprites[n].bViewport_Selected)
            draw_list->AddRect(min, max, IM_COL32(255, 0, 0, 255));
        else
            draw_list->AddRect(min, max, IM_COL32(0, 255, 0, 255));
    }

    // Rect Render
    if (Adding_Rect)
    {
        ImVec2 min = origin + (m_dragRect.Min * m_viewportScale);
        ImVec2 max = origin + (m_dragRect.Max * m_viewportScale);

        draw_list->AddRect(min, max, IM_COL32(255, 0, 0, 255));
    }

    draw_list->AddRect(canvas_p0, canvas_p1, IM_COL32(255, 255, 255, 255)); // canvas border
    draw_list->PopClipRect();

    // =================================
    // Scale Set
    // =================================
    if (ImGui::IsWindowHovered())
    {
        float wheel = ImGui::GetIO().MouseWheel;

        // Compute mouse position relative to the canvas
        ImVec2 mouse_pos_in_canvas_relative = (io.MousePos - canvas_p0 - m_viewportOffset) / m_viewportScale;

        if (wheel > 0)
            m_viewportScale *= 1.1f; // Zoom In
        else if (wheel < 0)
            m_viewportScale *= 0.9f; // Zoom Out

        // Scale Limit
        if (m_viewportScale < 0.1f)
            m_viewportScale = 0.1f;

        if (m_viewportScale > 100.f)
            m_viewportScale = 100.f;

        // Adjust viewport offset so zoom is centered on the mouse
        m_viewportOffset = io.MousePos - mouse_pos_in_canvas_relative * m_viewportScale - canvas_p0;
    }

    ImGui::End();
}

void SpriteEditor::DrawDetails()
{
    ImGui::Begin("Details##SpriteEditor");

    ImGuiTreeNodeFlags DefaultTreeNodeFlag = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth |
                                             ImGuiTreeNodeFlags_AllowItemOverlap | ImGuiTreeNodeFlags_FramePadding;

    // ==========================
    // Sprites
    // ==========================
    if (ImGui::TreeNodeEx("Sprites##SpriteEditorDetails", DefaultTreeNodeFlag))
    {
        static std::string CurTextureName;

        if (nullptr != m_pTex.Get())
            CurTextureName = ToString(m_pTex->GetKey());

        if (ImGui_TexturesComboUI(ImGui_LabelPrefix("Source Texture").c_str(), CurTextureName))
        {
            m_pTex = AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(CurTextureName));
            m_cellWidth = m_pTex->GetWidth();
            m_cellHeight = m_pTex->GetHeight();
            m_sprites.clear();
        }

        if (nullptr != m_pTex.Get())
        {
            ImGui::Image((void*)m_pTex->GetSRV().Get(), ImVec2(250.f, 250.f));
        }

        ImGui::TreePop();
    }

    // ==========================
    // Extract sprites
    // ==========================
    if (nullptr != m_pTex.Get())
    {
        if (ImGui::TreeNodeEx("Extract sprites##SpriteEditorDetails", DefaultTreeNodeFlag))
        {
            static vector<string> spriteExtractModes = {"Auto", "Grid"};
            static string CurMode = spriteExtractModes[0];

            ImGui_ComboUI(ImGui_LabelPrefix("Sprite Extract Mode").c_str(), CurMode, spriteExtractModes);

            // Grid option
            if (spriteExtractModes[1] == CurMode)
            {
                ImGui::DragInt(ImGui_LabelPrefix("Cell Width").c_str(), &m_cellWidth, 1.f, 0, m_pTex->GetWidth());
                ImGui::DragInt(ImGui_LabelPrefix("Cell Height").c_str(), &m_cellHeight, 1.f, 0, m_pTex->GetHeight());
                ImGui::Checkbox("Empty Auto Erase", &m_bEmptyAutoErase);
            }

            if (ImGui::Button("Extract..."))
            {
                // Auto
                if (spriteExtractModes[0] == CurMode)
                {
                    tPixel* pPixel = m_pTex->GetPixels();

                    for (int y = 0; y < (int)m_pTex->GetHeight(); y++)
                    {
                        for (int x = 0; x < (int)m_pTex->GetWidth(); x++)
                        {
                            int idx = (m_pTex->GetWidth() * y) + x;

                            if (pPixel[idx].a == 0)
                                continue;

                            ExtractSprite(pPixel, x, y, m_pTex->GetWidth(), m_pTex->GetHeight());
                        }
                    }

                    // Reload original image from GPU and restore pixel data
                    m_pTex->CaptureTex();
                }
                // Grid
                else
                {
                    int TexWidth = (int)m_pTex->GetWidth();
                    int TexHeight = (int)m_pTex->GetHeight();
                    int WidhtCount = TexWidth / m_cellWidth;
                    int HeightCount = TexHeight / m_cellHeight;

                    for (int y = 0; y < HeightCount; y++)
                    {
                        for (int x = 0; x < WidhtCount; x++)
                        {
                            ImRect rect;

                            rect.Min.x = float(m_cellWidth * x);
                            rect.Min.y = float(m_cellHeight * y);
                            rect.Max.x = float(m_cellWidth * x + m_cellWidth);
                            rect.Max.y = float(m_cellHeight * y + m_cellHeight);

                            // Auto-remove empty cells
                            bool bEmpty = true;
                            if (m_bEmptyAutoErase)
                            {
                                tPixel* pPixel = m_pTex->GetPixels();

                                for (int y = (int)rect.Min.y; y <= (int)rect.Max.y; y++)
                                {
                                    for (int x = (int)rect.Min.x; x <= (int)rect.Max.x; x++)
                                    {
                                        // Skip pixels outside the texture
                                        if (x < 0 || x >= TexWidth || y < 0 || y >= TexHeight)
                                            continue;

                                        int idx = (TexWidth * y) + x;

                                        if (pPixel[idx].a != 0)
                                        {
                                            bEmpty = false;
                                            break;
                                        }
                                    }

                                    if (!bEmpty)
                                        break;
                                }
                            }

                            if (m_bEmptyAutoErase && bEmpty)
                                continue;

                            // Create sprite
                            tSprite sprite;
                            sprite.Rect = rect;
                            sprite.bViewport_Selected = false;
                            sprite.bSpriteList_Selected = false;

                            m_sprites.push_back(sprite);
                        }
                    }
                }
            }

            ImGui::TreePop();
        }
    }

    // ==========================
    // Animation
    // ==========================
    if (ImGui::TreeNodeEx("Animation##SpriteEditorDetails", DefaultTreeNodeFlag))
    {
        if (nullptr != m_pAnim)
        {
            if (ImGui_AlignButton("Reverse", 0.f))
            {
                std::reverse(m_pAnim->m_vecFrm.begin(), m_pAnim->m_vecFrm.end());
            }

            ImGui::SameLine();

            if (ImGui_AlignButton("Load Meta Data", 1.f))
            {
                vector<wstring> vec;
                OpenFileDialog(vec, L"Sprite");

                if (1 == vec.size())
                {
                    m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vOffset = LoadMeta(vec[0]);
                }
                else
                {
                    if (vec.size() == m_pAnim->m_vecFrm.size())
                    {
                        for (size_t i = 0; i < vec.size(); i++)
                        {
                            m_pAnim->m_vecFrm[i].vOffset = LoadMeta(vec[i]);
                        }
                    }
                    else
                    {
                        if (!vec.empty()) // Cancel button
                            MessageBox(nullptr, L"Animation frame count does not match the number of meta data files.", L"Meta Data Load Failed!",
                                       MB_OK | MB_ICONERROR);
                    }
                }
            }

            ImGui::Separator();

            string StopPlay;

            if (m_bAnimPlay)
                StopPlay = "Animation Stop";
            else
                StopPlay = "Animation Play";

            if (ImGui::Button(StopPlay.c_str()))
            {
                m_bAnimPlay = !m_bAnimPlay;
            }

            char buffer[256];
            memset(buffer, 0, sizeof(buffer));

            string name = ToString(m_pAnim->GetName());
            strcpy_s(buffer, sizeof(buffer), name.c_str());
            if (ImGui::InputText(ImGui_LabelPrefix("Animation Name").c_str(), buffer, sizeof(buffer)))
            {
                m_pAnim->SetName(ToWstring(buffer));
            }

            if (ImGui::InputInt(ImGui_LabelPrefix("FPS").c_str(), &m_animFPS))
            {
                if (m_animFPS < 1)
                    m_animFPS = 1;

                for (size_t i = 0; i < m_pAnim->m_vecFrm.size(); i++)
                {
                    m_pAnim->m_vecFrm[i].Duration = 1.f / m_animFPS;
                }
            }

            ImGui::SliderInt(ImGui_LabelPrefix("Frame Index").c_str(), &m_pAnim->m_curFrmIdx, 0, (int)m_pAnim->m_vecFrm.size() - 1);

            ImGui::DragFloat2(ImGui_LabelPrefix("Animation Global Offset").c_str(), &m_vGlobalOffset.x);

            ImGui::DragFloat(ImGui_LabelPrefix("Animation Offset X").c_str(), &m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vOffset.x);

            ImGui::DragFloat(ImGui_LabelPrefix("Animation Offset Y").c_str(), &m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vOffset.y);

            ImGui::Text("Animation Offset");
            ImGui::SameLine();

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 150);
            if (ImGui::ArrowButton("##left", ImGuiDir_Left))
                m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vOffset.x -= 1.f;

            ImGui::SameLine();
            if (ImGui::ArrowButton("##Right", ImGuiDir_Right))
                m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vOffset.x += 1.f;

            ImGui::SameLine();
            if (ImGui::ArrowButton("##Up", ImGuiDir_Up))
                m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vOffset.y += 1.f;

            ImGui::SameLine();
            if (ImGui::ArrowButton("##Down", ImGuiDir_Down))
                m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vOffset.y -= 1.f;

            if (ImGui::DragFloat2(ImGui_LabelPrefix("Animation BackGround").c_str(), &m_vAnimBackGround.x, 1.f))
            {
                for (size_t i = 0; i < m_pAnim->m_vecFrm.size(); i++)
                {
                    m_pAnim->m_vecFrm[i].vBackground = m_vAnimBackGround;
                }
            }

            ImGui::Checkbox(ImGui_LabelPrefix("Use BackGround").c_str(), &m_pAnim->m_bUseBackGround);

            // Atlas Texture
            Ptr<Texture> pAtlas = m_pAnim->GetAtlasTex();
            if (nullptr != pAtlas)
            {
                ID3D11ShaderResourceView* pSRV = nullptr;
                pSRV = pAtlas->GetSRV().Get();
                ImGui_InputText("Atlas Texture", ToString(pAtlas->GetKey()));
                ImGui::Image((void*)pSRV, ImVec2((float)pAtlas->GetWidth(), (float)pAtlas->GetHeight()));
            }

            ImGui::Separator();
        }

        if (ImGui::Button("Load Animation"))
        {
            std::filesystem::path filePath = OpenFileDialog(L"AnimData/", TEXT("Animation Files\0*.anim\0All Files(*.*)\0*.*\0"));

            if (!filePath.empty()) // Check for cancel/close
            {
                if (nullptr != m_pAnim)
                    delete m_pAnim;

                m_pAnim = new Anim2D;
                if (m_pAnim->LoadAnim(filePath))
                {
                    // UV to Pixel
                    for (size_t i = 0; i < m_pAnim->m_vecFrm.size(); i++)
                    {
                        m_pAnim->m_vecFrm[i].Duration = 1.f / m_animFPS;
                        m_vGlobalOffset = Vec2();
                        m_pAnim->m_vecFrm[i].vOffset.x *= (float)m_pAnim->GetAtlasTex()->GetWidth();
                        m_pAnim->m_vecFrm[i].vOffset.y *= (float)m_pAnim->GetAtlasTex()->GetHeight();
                        m_vAnimBackGround.x = floor(0.5f + (m_pAnim->m_vecFrm[i].vBackground.x * (float)m_pAnim->GetAtlasTex()->GetWidth()));
                        m_vAnimBackGround.y = floor(0.5f + (m_pAnim->m_vecFrm[i].vBackground.y * (float)m_pAnim->GetAtlasTex()->GetHeight()));
                    }
                }
                else
                {
                    // Animation load failed
                    delete m_pAnim;
                    m_pAnim = nullptr;
                }
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Save Animation"))
        {
            std::filesystem::path filePath = SaveFileDialog(L"AnimData/", TEXT("Animation Files\0*.anim\0All Files(*.*)\0*.*\0"));

            if (!filePath.empty()) // Check for cancel/close
            {
                if (".anim" != filePath.extension())
                    filePath.replace_extension(".anim");

                if (nullptr != m_pAnim)
                {
                    vector<tAnim2DFrm> OriginVec(m_pAnim->m_vecFrm.begin(), m_pAnim->m_vecFrm.end());

                    // Pixel to UV
                    for (size_t i = 0; i < m_pAnim->m_vecFrm.size(); i++)
                    {
                        m_pAnim->m_vecFrm[i].Duration = 1.f / m_animFPS;
                        m_pAnim->m_vecFrm[i].vOffset += m_vGlobalOffset;
                        m_pAnim->m_vecFrm[i].vOffset.x /= (float)m_pAnim->GetAtlasTex()->GetWidth();
                        m_pAnim->m_vecFrm[i].vOffset.y /= (float)m_pAnim->GetAtlasTex()->GetHeight();
                        m_pAnim->m_vecFrm[i].vBackground.x = m_vAnimBackGround.x / (float)m_pAnim->GetAtlasTex()->GetWidth();
                        m_pAnim->m_vecFrm[i].vBackground.y = m_vAnimBackGround.y / (float)m_pAnim->GetAtlasTex()->GetHeight();
                    }

                    if (m_pAnim->GetName().empty())
                        m_pAnim->SetName(filePath.stem());

                    m_pAnim->SaveAnim(filePath);
                    m_pAnim->m_vecFrm = OriginVec;
                }
            }
        }

        ImGui::TreePop();
    }

    ImGui::End();
}

void SpriteEditor::DrawSpriteList()
{
    ImGui::Begin("Sprite List##SpriteEditor", 0, ImGuiWindowFlags_HorizontalScrollbar);

    if (nullptr != m_pTex.Get())
    {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        for (int i = 1; i <= m_sprites.Size; i++)
        {
            int idx = i - 1;
            ImVec2 TextureSize = ImVec2((float)m_pTex->GetWidth(), (float)m_pTex->GetHeight());

            ImU32 borderColor = IM_COL32(255, 255, 255, 255);

            if (m_sprites[idx].bSpriteList_Selected)
                borderColor = IM_COL32(255, 0, 0, 255);

            ImGui::ImageButton((void*)m_pTex->GetSRV().Get(), ImVec2(100.f, 100.f), m_sprites[idx].Rect.Min / TextureSize,
                               m_sprites[idx].Rect.Max / TextureSize);

            draw_list->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), borderColor);

            if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                ImRect rect;
                rect.Min = ImGui::GetItemRectMin();
                rect.Max = ImGui::GetItemRectMax();
                if (rect.Contains(ImGui::GetIO().MousePos))
                {
                    m_sprites[idx].bSpriteList_Selected = !m_sprites[idx].bSpriteList_Selected;
                }
            }

            float Widht = ImGui::GetContentRegionAvail().x;
            int col = (int)Widht / 100;
            if (col <= 0)
                col = 1;

            if (i % col != 0)
                ImGui::SameLine();
        }
    }

    // Create Animation
    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
        ImGui::OpenPopup("CreateAnimation_popup");

    if (ImGui::BeginPopup("CreateAnimation_popup"))
    {
        if (ImGui::MenuItem("Create Animation##SpriteList", NULL, false, m_sprites.Size > 0))
        {
            if (nullptr != m_pAnim)
                delete m_pAnim;

            m_pAnim = new Anim2D;
            m_pAnim->m_atlasTex = m_pTex;

            for (int i = 0; i < m_sprites.Size; i++)
            {
                ImVec2 vTextureSize = ImVec2((float)m_pTex->GetWidth(), (float)m_pTex->GetHeight());

                if (m_sprites[i].bSpriteList_Selected)
                {
                    tAnim2DFrm AnimData;

                    // Convert to UV coordinates
                    AnimData.vLeftTop = m_sprites[i].Rect.GetTL() / vTextureSize;
                    AnimData.vSlice = m_sprites[i].Rect.GetSize() / vTextureSize;
                    AnimData.vOffset = Vec2(0.f, 0.f);
                    AnimData.vBackground = Vec2(0.f, 0.f);
                    AnimData.Duration = 1.f / m_animFPS;

                    m_pAnim->m_vecFrm.push_back(AnimData);
                }

                m_sprites[i].bSpriteList_Selected = false;
            }

            // Discard the animation if no sprite was selected
            if (m_pAnim->m_vecFrm.empty())
            {
                delete m_pAnim;
                m_pAnim = nullptr;
            }
        }

        ImGui::EndPopup();
    }
    ImGui::End();
}

void SpriteEditor::DrawAnimationViewport()
{
    ImGui::Begin("Animation Viewport##SpriteEditor");

    ImVec2 canvas_LT = ImGui::GetCursorScreenPos();
    ImVec2 canvas_sz = ImGui::GetContentRegionAvail();
    if (canvas_sz.x < 50.0f)
        canvas_sz.x = 50.0f;
    if (canvas_sz.y < 50.0f)
        canvas_sz.y = 50.0f;
    ImVec2 canvas_RB = canvas_LT + canvas_sz;

    // Draw border and background color
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(canvas_LT, canvas_RB, IM_COL32(50, 50, 50, 255));
    draw_list->AddRect(canvas_LT, canvas_RB, IM_COL32(255, 255, 255, 255));

    draw_list->AddLine(ImVec2(canvas_LT.x, canvas_LT.y + (canvas_sz.y / 2.f)), ImVec2(canvas_RB.x, canvas_LT.y + (canvas_sz.y / 2.f)),
                       IM_COL32(255, 0, 0, 255)); // horizontal axis
    draw_list->AddLine(ImVec2(canvas_LT.x + (canvas_sz.x / 2.f), canvas_LT.y), ImVec2(canvas_LT.x + (canvas_sz.x / 2.f), canvas_RB.y),
                       IM_COL32(0, 0, 255, 255)); // vertical axis

    if (nullptr != m_pAnim)
    {
        ImVec2 RenderSize = ImGui::GetContentRegionAvail();

        RenderSize.x = m_pAnim->m_atlasTex->GetWidth() * m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vSlice.x;
        RenderSize.y = m_pAnim->m_atlasTex->GetHeight() * m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vSlice.y;

        ImVec2 vLT = canvas_LT + (canvas_sz / 2.f) - (RenderSize / 2.f);
        ImVec2 vOffset = m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vOffset + m_vGlobalOffset;
        vLT.x += vOffset.x;
        vLT.y += vOffset.y;
        ImVec2 uv0 = m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vLeftTop;
        ImVec2 uv1 = m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vLeftTop + m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].vSlice;

        draw_list->AddImage((void*)m_pAnim->GetAtlasTex()->GetSRV().Get(), vLT, vLT + RenderSize, uv0, uv1);
    }

    ImGui::End();
}

void SpriteEditor::DrawAnimationList()
{
    ImGui::Begin("Animation List##SpriteEditor", 0, ImGuiWindowFlags_HorizontalScrollbar);

    if (nullptr != m_pAnim)
    {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        for (UINT i = 0; i < m_pAnim->m_vecFrm.size(); i++)
        {
            ImGui::Image((void*)m_pAnim->GetAtlasTex()->GetSRV().Get(), ImVec2(100.f, 100.f), m_pAnim->m_vecFrm[i].vLeftTop,
                         m_pAnim->m_vecFrm[i].vLeftTop + m_pAnim->m_vecFrm[i].vSlice);

            // Drag & Drop
            if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
            {
                ImGui::Image((void*)m_pAnim->GetAtlasTex()->GetSRV().Get(), ImVec2(100.f, 100.f), m_pAnim->m_vecFrm[i].vLeftTop,
                             m_pAnim->m_vecFrm[i].vLeftTop + m_pAnim->m_vecFrm[i].vSlice);

                ImGui::SetDragDropPayload("ANIMATION_LIST_SPRITE", &i, sizeof(int));
                ImGui::EndDragDropSource();
            }

            // Drag & Drop
            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ANIMATION_LIST_SPRITE"))
                {
                    int idx = *(const int*)payload->Data;
                    std::swap(m_pAnim->m_vecFrm[i], m_pAnim->m_vecFrm[idx]);
                    m_pAnim->m_curFrmIdx = i;
                }

                ImGui::EndDragDropTarget();
            }

            ImU32 borderColor = IM_COL32(255, 255, 255, 255);
            if (i == m_pAnim->m_curFrmIdx)
                borderColor = IM_COL32(255, 0, 0, 255);

            draw_list->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), borderColor);

            if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                m_pAnim->m_curFrmIdx = i;
            }

            ImGui::SameLine();
        }
    }

    ImGui::End();
}

void SpriteEditor::finaltick()
{
    if (nullptr == m_pAnim || !m_bAnimPlay)
        return;

    m_pAnim->m_fAccTime += DT_ENGINE;

    if (m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].Duration < m_pAnim->m_fAccTime)
    {
        m_pAnim->m_fAccTime -= m_pAnim->m_vecFrm[m_pAnim->m_curFrmIdx].Duration;
        ++m_pAnim->m_curFrmIdx;
        if (m_pAnim->m_vecFrm.size() <= m_pAnim->m_curFrmIdx)
        {
            m_pAnim->m_curFrmIdx = 0;
        }
    }
}

void SpriteEditor::render(bool* open)
{
    // =====================================
    // DockSpace
    // =====================================
    ImGuiWindowClass window_class;
    window_class.ClassId = ImGui::GetMainViewport()->ID;
    window_class.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoDockingSplitOther;
    window_class.DockingAllowUnclassed = true;
    ImGui::SetNextWindowClass(&window_class);

    if (!ImGui::Begin(ToString(GetName()).c_str(), open))
    {
        ImGui::End();
        return;
    }

    ImGuiID dockSpace = ImGui::GetID("Sprite Editor DockSpace");
    ImGui::DockSpace(dockSpace);

    // =====================================
    // Sprite Editor Render
    // =====================================
    render();

    ImGui::End();
}

int SpriteEditor::ExtractSprite(tPixel* pPixel, int _x, int _y, int _width, int _height)
{
    // Right → Bottom → Left → Top
    int dx[4] = {1, 0, -1, 0};
    int dy[4] = {0, 1, 0, -1};

    ImRect rect;
    rect.Min.x = (float)_x;
    rect.Min.y = (float)_y;
    rect.Max.x = (float)_x;
    rect.Max.y = (float)_y;

    std::queue<std::pair<int, int>> Q;

    Q.push({_x, _y});
    pPixel[_y * _width + _x].a = 0;

    while (!Q.empty())
    {
        auto pos = Q.front();
        Q.pop();

        for (int dir = 0; dir < 4; dir++)
        {
            int nx = pos.first + dx[dir];
            int ny = pos.second + dy[dir];

            // Bounds check
            if (nx >= 0 && nx < _width && ny >= 0 && ny < _height)
            {
                int newIdx = ny * _width + nx;

                if (0 == pPixel[newIdx].a)
                    continue;

                if (rect.Min.x >= nx)
                    rect.Min.x = (float)nx;
                if (rect.Min.y >= ny)
                    rect.Min.y = (float)ny;
                if (rect.Max.x <= nx)
                    rect.Max.x = (float)nx;
                if (rect.Max.y <= ny)
                    rect.Max.y = (float)ny;

                Q.push({nx, ny});
                pPixel[newIdx].a = 0;
            }
        }
    }

    // Enforce minimum size
    if (rect.GetArea() > 3.f)
    {
        float padding = 1.f;

        rect.Min.x -= padding;
        rect.Min.y -= padding;
        rect.Max.x += padding;
        rect.Max.y += padding;

        tSprite sprite;
        sprite.Rect = rect;
        sprite.bViewport_Selected = false;
        sprite.bSpriteList_Selected = false;

        m_sprites.push_back(sprite);
        return true;
    }

    return false;
}

int SpriteEditor::AlignSprite(tSprite& _sprite)
{
    if (nullptr == m_pTex)
        return false;

    tPixel* pPixel = m_pTex->GetPixels();
    int texWidth = m_pTex->GetWidth();
    int texHeight = m_pTex->GetHeight();

    for (int y = (int)_sprite.Rect.Min.y; y <= (int)_sprite.Rect.Max.y; y++)
    {
        for (int x = (int)_sprite.Rect.Min.x; x <= (int)_sprite.Rect.Max.x; x++)
        {
            // Skip pixels outside the texture
            if (x < 0 || x >= texWidth || y < 0 || y >= texHeight)
            {
                return false;
            }

            int idx = (m_pTex->GetWidth() * y) + x;

            if (pPixel[idx].a == 0)
                continue;

            int result = ExtractSprite(pPixel, x, y, texWidth, texHeight);
            m_pTex->CaptureTex(); // Reload original image from GPU and restore pixel data

            if (result)
                return true;
            else
                return false;
        }
    }

    return false;
}

} // namespace forest
