#pragma once

#include "Module.h"

class ModuleEditor : public Module
{
public:
    ModuleEditor() = default;
    ~ModuleEditor() override = default;

    void render() override;

private:
    void drawDockSpace();
    void drawMainMenuBar();

    bool showDemo = false;
    bool showAbout = false;
};