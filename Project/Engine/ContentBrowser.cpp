#include "pch.h"
#include "ContentBrowser.h"
#include "PathMgr.h"
#include "AssetMgr.h"


namespace forest
{
ContentBrowser::ContentBrowser()
    : m_currentDirectory()
    , m_directoryIcon(nullptr)
    , m_fileIcon(nullptr)
{
}

ContentBrowser::~ContentBrowser()
{
}

void ContentBrowser::init()
{
    m_currentDirectory = PathMgr::GetContentPath();
    m_directoryIcon = AssetMgr::GetInst()->Load<Texture>(L"Icons/ContentBrowser/DirectoryIcon.png", L"Icons/ContentBrowser/DirectoryIcon.png");
    m_fileIcon = AssetMgr::GetInst()->Load<Texture>(L"Icons/ContentBrowser/FileIcon.png", L"Icons/ContentBrowser/FileIcon.png");
}

void ContentBrowser::render()
{
    ImGui_SetWindowClass(EDITOR_TYPE::LEVEL);
    ImGui::Begin("Content Browser");

    // Back button
    if (m_currentDirectory != std::filesystem::path(PathMgr::GetContentPath()))
    {
        if (ImGui::Button("Go Back"))
        {
            // strip trailing L"/" before going up
            if (!m_currentDirectory.has_stem())
                m_currentDirectory = m_currentDirectory.parent_path();

            m_currentDirectory = m_currentDirectory.parent_path();
            m_currentDirectory += L"/";
        }

        ImGui::Separator();
    }

    static float padding = 16.0f;
    static float thumbnailSize = 110.0f;

    ImGui::Columns(1);

    float cellSize = thumbnailSize + padding;

    float panelWidth = ImGui::GetContentRegionAvail().x;
    int columnCount = (int)(panelWidth / cellSize);
    if (columnCount < 1)
        columnCount = 1;

    ImGui::Columns(columnCount, 0, false);

    for (auto& directoryEntry : std::filesystem::directory_iterator(m_currentDirectory))
    {
        const auto& path = directoryEntry.path();
        auto relativePath = std::filesystem::relative(path, PathMgr::GetContentPath());
        string relativePathString = relativePath.string();

        ImGui::PushID(relativePath.filename().string().c_str());

        Ptr<Texture> icon = directoryEntry.is_directory() ? m_directoryIcon : m_fileIcon;

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::ImageButton((void*)icon->GetSRV().Get(), {thumbnailSize, thumbnailSize});

        // Drag & Drop
        if (ImGui::BeginDragDropSource())
        {
            ImGui::Text("%s", relativePathString.c_str(), relativePathString.size());

            // load on demand if it's a texture format
            if (relativePath.extension() == ".png" || relativePath.extension() == ".PNG" || relativePath.extension() == ".bmp" ||
                relativePath.extension() == ".BMP" || relativePath.extension() == ".jpg" || relativePath.extension() == ".JPG" ||
                relativePath.extension() == ".jpeg" || relativePath.extension() == ".JPEG")
            {
                AssetMgr::GetInst()->Load<Texture>(relativePath, relativePath);
            }

            ImGui::SetDragDropPayload("CONTENT_BROWSER_ITEM", relativePathString.c_str(), relativePathString.size());
            ImGui::EndDragDropSource();
        }

        ImGui::PopStyleColor();

        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            if (directoryEntry.is_directory())
                m_currentDirectory /= path.filename();
        }
        ImGui::TextWrapped(relativePath.filename().string().c_str());

        ImGui::NextColumn();

        ImGui::PopID();
    }

    ImGui::End();
}

} // namespace forest
