#pragma once

#include "Module.h"
#include <string>

class ModuleEditor : public Module
{
public:
    ModuleEditor(HWND hWnd) : hWnd(hWnd) {}
    ~ModuleEditor() override = default;

    bool init() override;
    void render() override;
    void postRender() override;

private:
    void drawDockSpace();
    void drawMainMenuBar();
    void drawConsole();
    void drawConfiguration();
    void updateFrameStats();
    void drawWindowOptions();
    void drawHardware();
    void drawAbout();
    void queryHardwareInfo();
    void setFullscreen(bool enable);
    void setResizable(bool enable);
    void setClientSize(int width, int height);

    //Console
    bool showDemo = false;
    bool showAbout = false;
    bool showConsole = true;
    bool consoleAutoScroll = true;
    ImGuiTextFilter consoleFilter;

	//Configuration
    bool showConfig = true;
    static constexpr int HISTORY_SIZE = 100;
    float fpsLog[HISTORY_SIZE] = {};
    float msLog[HISTORY_SIZE] = {};
    int historyOffset = 0;

	//Hardware info
    HWND hWnd = nullptr;
    bool fullscreen = false;
    bool resizable = true;
    int winWidth = 0;
    int winHeight = 0;
    bool pendingFullscreen = false;
    bool pendingResizable = false;
    bool pendingSize = false;
    RECT windowedRect = {};
    LONG_PTR windowedStyle = 0;
    std::string cpuBrand;
    std::string gpuName;
    int cpuCount = 0;
    unsigned long long totalRamMB = 0;
    unsigned long long dedicatedVramMB = 0;
    unsigned int gpuVendorId = 0;
    unsigned int gpuDeviceId = 0;
};