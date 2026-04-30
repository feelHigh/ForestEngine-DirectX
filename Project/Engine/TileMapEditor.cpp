#include "pch.h"
#include "TileMapEditor.h"


namespace forest
{
TileMapEditor::TileMapEditor()
    : Editor(EDITOR_TYPE::TILEMAP)
    , m_tileMap(nullptr)
    , m_viewportOffset()
    , m_viewportScale(1.f)
    , m_selectedImgIdx(-1)
    , m_drawMode(DRAW_MODE::PAINT)
{
}

TileMapEditor::~TileMapEditor()
{
}

void TileMapEditor::finaltick()
{
    if (nullptr != m_tileMap)
    {
        if (m_tileMap->GetOwner()->IsDead())
            m_tileMap = nullptr;
    }
}

void TileMapEditor::render(bool* open)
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

    ImGuiID dockSpace = ImGui::GetID("TileMap Editor DockSpace");
    ImGui::DockSpace(dockSpace);

    // =====================================
    // TileMap Editor Render
    // =====================================
    render();

    ImGui::End();
}

void TileMapEditor::render()
{
    ImGui_SetWindowClass(GetEditorType());
    DrawViewport();

    ImGui_SetWindowClass(GetEditorType());
    DrawDetails();

    ImGui_SetWindowClass(GetEditorType());
    DrawTileSet();
}

void TileMapEditor::DrawViewport()
{
    ImGui::Begin("Viewport##TileMapEditor");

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

    ImRect canvasRect;
    canvasRect.Min = canvas_p0;
    canvasRect.Max = canvas_p1;

    // Draw border and background color
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(canvas_p0, canvas_p1, IM_COL32(50, 50, 50, 255));

    // This will catch our interactions
    ImGui::InvisibleButton("canvas", canvas_sz,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight); // Held
    const ImVec2 origin = canvas_p0 + m_viewportOffset;
    const ImVec2 mouse_pos_in_canvas = io.MousePos - origin;

    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Right))
    {
        m_viewportOffset += io.MouseDelta;
    }

    // Clip rendering to canvas area
    draw_list->PushClipRect(canvas_p0, canvas_p1, true);
    if (nullptr != m_tileMap)
    {
        ImVec2 RenderSize = m_tileMap->m_vTileRenderSize;

        for (int y = 0; y < (int)m_tileMap->m_iTileCountY; y++)
        {
            for (int x = 0; x < (int)m_tileMap->m_iTileCountX; x++)
            {
                ImVec2 LT = ImVec2((float)x, (float)y) * RenderSize * m_viewportScale;
                ImVec2 RB = LT + RenderSize * m_viewportScale;

                int idx = m_tileMap->m_iTileCountX * y + x;

                // Image Render
                if (nullptr != m_tileMap->m_tileAtlas)
                {
                    if (m_tileMap->m_vecTileInfo[idx].bRender)
                    {
                        draw_list->AddImage((void*)m_tileMap->m_tileAtlas->GetSRV().Get(), origin + LT, origin + RB,
                                            m_tileMap->m_vecTileInfo[idx].vLeftTopUV,
                                            m_tileMap->m_vecTileInfo[idx].vLeftTopUV + m_tileMap->m_vSliceSizeUV);
                    }
                }

                // Border Render
                draw_list->AddRect(origin + LT, origin + RB, IM_COL32(255, 255, 255, 255));

                ImRect rect;
                rect.Min = origin + LT;
                rect.Max = origin + RB;

                if (canvasRect.Contains(io.MousePos) && rect.Contains(io.MousePos))
                {
                    // Hovering Border Render
                    draw_list->AddRect(origin + LT, origin + RB, IM_COL32(255, 0, 0, 255));

                    // Draw
                    if (m_drawMode == DRAW_MODE::PAINT)
                    {
                        if ((ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseDragging(ImGuiMouseButton_Left)) && m_selectedImgIdx != -1)
                        {
                            m_tileMap->SetTileIndex(y, x, m_selectedImgIdx);
                        }
                    }
                    else if (m_drawMode == DRAW_MODE::ERASER)
                    {
                        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseDragging(ImGuiMouseButton_Left))
                        {
                            m_tileMap->m_vecTileInfo[idx].vLeftTopUV = Vec2();
                            m_tileMap->m_vecTileInfo[idx].bRender = false;
                            m_tileMap->m_vecTileInfo[idx].ImageIndex = -1;
                        }
                    }
                    else if (m_drawMode == DRAW_MODE::FILL)
                    {
                        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && m_selectedImgIdx != -1)
                        {
                            FillTileMap(x, y, m_tileMap->m_vecTileInfo[idx].ImageIndex);
                        }
                    }
                }
            }
        }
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
        if (m_viewportScale < 1e-3f)
            m_viewportScale = 1e-3f;

        if (m_viewportScale > 100.f)
            m_viewportScale = 100.f;

        // Adjust viewport offset so zoom is centered on the mouse
        m_viewportOffset = io.MousePos - mouse_pos_in_canvas_relative * m_viewportScale - canvas_p0;
    }

    ImGui::End();
}

void TileMapEditor::DrawDetails()
{
    ImGui::Begin("Details##TileMapEditor");

    if (nullptr != m_tileMap)
    {
        int TileCountX = m_tileMap->m_iTileCountX;
        int TileCountY = m_tileMap->m_iTileCountY;

        if (ImGui::InputInt(ImGui_LabelPrefix("Tile Count X").c_str(), &TileCountX, 1, 100, ImGuiInputTextFlags_EnterReturnsTrue))
        {
            if (TileCountX < 1)
                TileCountX = 1;

            m_tileMap->SetTileCount(TileCountX, TileCountY);
        }

        if (ImGui::InputInt(ImGui_LabelPrefix("Tile Count Y").c_str(), &TileCountY, 1, 100, ImGuiInputTextFlags_EnterReturnsTrue))
        {
            if (TileCountY < 1)
                TileCountY = 1;

            m_tileMap->SetTileCount(TileCountX, TileCountY);
        }

        ImGui::DragFloat2(ImGui_LabelPrefix("Tile Render Size").c_str(), &m_tileMap->m_vTileRenderSize.x, 1.f, 0.f, D3D11_FLOAT32_MAX);

        ImGui::Text("Draw Mode");
        ImGui::SameLine();
        ImGui::RadioButton("Paint", (int*)&m_drawMode, (int)DRAW_MODE::PAINT);
        ImGui::SameLine();
        ImGui::RadioButton("Eraser", (int*)&m_drawMode, (int)DRAW_MODE::ERASER);
        ImGui::SameLine();
        ImGui::RadioButton("Fill", (int*)&m_drawMode, (int)DRAW_MODE::FILL);
    }

    ImGui::End();
}

void TileMapEditor::DrawTileSet()
{
    ImGui::Begin("TileSet##TileMapEditor", 0, ImGuiWindowFlags_HorizontalScrollbar);

    if (nullptr != m_tileMap)
    {
        if (ImGui::DragFloat2(ImGui_LabelPrefix("Tile Pixel Size").c_str(), &m_tileMap->m_vTilePixelSize.x, 1.f, 0, D3D11_FLOAT32_MAX))
        {
            // Recompute slice size
            if (nullptr != m_tileMap->m_tileAtlas)
                m_tileMap->SetTileAtlas(m_tileMap->m_tileAtlas, m_tileMap->m_vTilePixelSize);
        }

        string CurTextureName = string();

        if (nullptr != m_tileMap->GetTileAtlas())
            CurTextureName = ToString(m_tileMap->GetTileAtlas()->GetKey());

        if (ImGui_TexturesComboUI(ImGui_LabelPrefix("Tile Sheet Texture").c_str(), CurTextureName))
        {
            m_tileMap->SetTileAtlas(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(CurTextureName)), m_tileMap->m_vTilePixelSize);
        }

        ImGui::Separator();

        if (nullptr != m_tileMap->GetTileAtlas() && m_tileMap->m_vTilePixelSize.x > 0 && m_tileMap->m_vTilePixelSize.y > 0)
        {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();

            int col = int(m_tileMap->GetTileAtlas()->GetWidth() / m_tileMap->m_vTilePixelSize.x);
            int row = int(m_tileMap->GetTileAtlas()->GetHeight() / m_tileMap->m_vTilePixelSize.y);

            int TileCount = 0;
            float Widht = ImGui::GetContentRegionAvail().x;
            int NextLineCount = int(Widht / 64.f);

            for (int y = 0; y < row; y++)
            {
                for (int x = 0; x < col; x++)
                {
                    ImVec2 uv0 = ImVec2(m_tileMap->m_vSliceSizeUV.x * x, m_tileMap->m_vSliceSizeUV.y * y);
                    ImVec2 uv1 = uv0 + m_tileMap->m_vSliceSizeUV;

                    ImGui::Image((void*)m_tileMap->GetTileAtlas()->GetSRV().Get(), ImVec2(64.f, 64.f), uv0, uv1);

                    int ImageIdx = col * y + x;

                    ImU32 borderColor = IM_COL32(255, 255, 255, 255);
                    if (ImageIdx == m_selectedImgIdx)
                        borderColor = IM_COL32(255, 0, 0, 255);

                    draw_list->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), borderColor);

                    if (ImGui::IsItemHovered())
                    {
                        draw_list->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), IM_COL32(255, 0, 0, 255));

                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
                        {
                            if (m_selectedImgIdx == ImageIdx)
                                m_selectedImgIdx = -1; // Deselect
                            else
                                m_selectedImgIdx = ImageIdx; // Select
                        }
                    }

                    TileCount += 1;
                    if (NextLineCount != TileCount)
                    {
                        ImGui::SameLine();
                    }
                    else
                    {
                        TileCount = 0;
                    }
                }
            }
        }
    }

    ImGui::End();
}

void TileMapEditor::FillTileMap(int _startX, int _startY, int _TargetIdx)
{
    vector<vector<int>> visited(m_tileMap->m_iTileCountY, vector<int>(m_tileMap->m_iTileCountX));

    int dx[4] = {1, 0, -1, 0};
    int dy[4] = {0, 1, 0, -1};

    m_tileMap->SetTileIndex(_startY, _startX, m_selectedImgIdx);

    std::queue<std::pair<int, int>> Q;

    Q.push({_startX, _startY});
    visited[_startY][_startX] = true;

    while (!Q.empty())
    {
        auto pos = Q.front();
        Q.pop();

        for (int dir = 0; dir < 4; dir++)
        {
            int nx = pos.first + dx[dir];
            int ny = pos.second + dy[dir];

            if (nx < 0 || nx >= (int)m_tileMap->m_iTileCountX || ny < 0 || ny >= (int)m_tileMap->m_iTileCountY)
                continue;

            int idx = ny * m_tileMap->m_iTileCountX + nx;
            if (m_tileMap->m_vecTileInfo[idx].ImageIndex == _TargetIdx && !visited[ny][nx])
            {
                m_tileMap->SetTileIndex(ny, nx, m_selectedImgIdx);
                Q.push({nx, ny});
                visited[ny][nx] = true;
            }
        }
    }
}

} // namespace forest
