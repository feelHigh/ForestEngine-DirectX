#pragma once


namespace forest
{
class Engine : public Singleton<Engine>
{
    SINGLE(Engine);

private:
    HWND m_hMainWnd;
    Vec2 m_vResolution;

public:
    void SetResolution(Vec2 resolution) { m_vResolution = resolution; }
    Vec2 GetResolution() const { return m_vResolution; }
    HWND GetMainWind() const { return m_hMainWnd; }

public:
    int init(HWND _hWnd, Vec2 _vResolution);
    void progress();
};

} // namespace forest
