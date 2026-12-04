#pragma once

#include "Module.h"

class ModuleEditor : public Module
{
public:
    ModuleEditor() = default;
    ~ModuleEditor() override = default;

    bool init() override;
    void render() override;

private:
    void drawDockSpace();
    void drawMainMenuBar();
    void drawConsole();
    void drawConfiguration();
    void updateFrameStats();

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
};