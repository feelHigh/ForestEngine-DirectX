#include "pch.h"
#include "SoundEditor.h"


namespace forest
{
SoundEditor::SoundEditor()
    : Editor(EDITOR_TYPE::SOUND)
    , m_sound(nullptr)
    , m_playPosition(0)
    , m_volume(0.5f)
    , m_pitch(1.f)
{
}

SoundEditor::~SoundEditor()
{
}

void SoundEditor::render(bool* open)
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

    ImGuiID dockSpace = ImGui::GetID("Sound Editor DockSpace");
    ImGui::DockSpace(dockSpace);

    // =====================================
    // Material Editor Render
    // =====================================
    render();

    ImGui::End();
}

void SoundEditor::render()
{
    if (nullptr == m_sound.Get())
        return;

    ImGui_SetWindowClass(GetEditorType());
    DrawDetails();
}

void SoundEditor::DrawDetails()
{
    ImGui::Begin("Details##SoundEditor");

    ImGui_InputText("Sound Name", ToString(m_sound->GetName()));

    if (ImGui::SliderFloat(ImGui_LabelPrefix("Volume").c_str(), &m_volume, 0.f, 1.f))
        m_sound->SetVolume(m_volume);

    if (ImGui::SliderFloat(ImGui_LabelPrefix("Pitch").c_str(), &m_pitch, 0.f, 5.f))
        m_sound->SetPitch(m_pitch);

    if (ImGui::SliderInt(ImGui_LabelPrefix("Progress").c_str(), &m_playPosition, 0, m_sound->GetLength()))
        m_sound->SetPosition(m_playPosition);

    ImGui::ProgressBar((float)m_sound->GetPosition() / (float)m_sound->GetLength());

    if (m_sound->IsPlaying())
    {
        m_playPosition = m_sound->GetPosition();

        if (ImGui::Button("Pause", ImVec2(120, 0)))
        {
            m_sound->Pause();
        }
    }
    else
    {
        if (ImGui::Button("Play", ImVec2(120, 0)))
        {
            if (m_sound->IsPaused())
                m_sound->Pause(false);
            else
            {
                m_sound->Play2D(1, m_volume, false);
                m_sound->SetPosition(m_playPosition);
            }
        }
    }

    ImGui::SameLine();

    if (ImGui::Button("Stop", ImVec2(120, 0)))
    {
        m_playPosition = 0;
        m_sound->Stop();
    }

    ImGui::End();
}

void SoundEditor::SetSound(Ptr<Sound> _Sound)
{
    if (nullptr != m_sound)
    {
        m_playPosition = 0;
        m_sound->Stop();
    }

    m_sound = _Sound;
}
} // namespace forest
