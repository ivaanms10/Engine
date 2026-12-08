#pragma once

#include "Module.h"

#include <array>
#include <string>

class ModuleEditor : public Module
{
public:
    explicit ModuleEditor(HWND hWnd) : hWnd(hWnd) {}
    ~ModuleEditor() override = default;

    bool init() override;
    void render() override;
    void postRender() override;

private:
    void drawDockSpace();
    void drawMainMenuBar();
    void drawConsole();
    void drawConfiguration();
    void drawWindowOptions();
    void drawHardware() const;
    void drawAbout();
    void updateFrameStats();
    void queryHardwareInfo();
    void setFullscreen(bool enable);
    void setResizable(bool enable) const;
    void setClientSize(int width, int height) const;

private:
    HWND hWnd = nullptr;

    bool showDemo = false;
    bool showAbout = false;
    bool showConsole = true;
    bool showConfig = true;

    // Console
    bool consoleAutoScroll = true;
    ImGuiTextFilter consoleFilter;

    // FPS
    static constexpr int HISTORY_SIZE = 100;
    std::array<float, HISTORY_SIZE> fpsLog = {};
    std::array<float, HISTORY_SIZE> msLog = {};
    int historyOffset = 0;           

    // Window options
    bool fullscreen = false;
    bool resizable = true;
    int winWidth = 0;
    int winHeight = 0;
    bool pendingFullscreen = false;
    bool pendingResizable = false;
    bool pendingSize = false;
    RECT windowedRect = {};
    LONG_PTR windowedStyle = 0;

    // Hardware information
    std::string cpuBrand;
    std::string gpuName;
    int cpuCount = 0;
    unsigned long long totalRamMB = 0;
    unsigned long long dedicatedVramMB = 0;
    unsigned int gpuVendorId = 0;
    unsigned int gpuDeviceId = 0;
};