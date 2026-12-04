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

    bool showDemo = false;
    bool showAbout = false;
    bool showConsole = true;
    bool consoleAutoScroll = true;
    ImGuiTextFilter consoleFilter;
};