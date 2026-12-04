#include "Globals.h"
#include "ModuleEditor.h"
#include "Application.h" 

#include <shellapi.h>
#include <cmath>
#include <cstdio>  

static void openBrowser(const char* url)
{
    ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL);
}

bool ModuleEditor::init()
{
    LOG("ModuleEditor init");
    return true;
}

void ModuleEditor::render()
{
    updateFrameStats();
    drawDockSpace();
    drawMainMenuBar();

    if (showConsole) {
        drawConsole();
    }
        
    if (showConfig) {
        drawConfiguration();
    }
        
    if (showDemo) {
        ImGui::ShowDemoWindow(&showDemo);
    }
}

void ModuleEditor::drawDockSpace()
{
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
}

void ModuleEditor::drawMainMenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Quit"))
                PostQuitMessage(0);

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View"))
        {
            ImGui::MenuItem("Console", nullptr, &showConsole);
            ImGui::MenuItem("Configuration", nullptr, &showConfig);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help"))
        {
            if (ImGui::MenuItem("Gui Demo"))
                showDemo = !showDemo;

            if (ImGui::MenuItem("Documentation"))
                openBrowser("https://github.com/TU_USUARIO/TU_REPO/wiki");

            if (ImGui::MenuItem("Download latest"))
                openBrowser("https://github.com/TU_USUARIO/TU_REPO/releases");

            if (ImGui::MenuItem("Report a bug"))
                openBrowser("https://github.com/TU_USUARIO/TU_REPO/issues");

            if (ImGui::MenuItem("About"))
                showAbout = !showAbout;

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void ModuleEditor::drawConsole()
{
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y * 0.7f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x * 0.6f, vp->WorkSize.y * 0.3f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Console", &showConsole))
    {
        ImGui::End();
        return;
    }

    if (ImGui::Button("Clear"))
        clearLogLines();

    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &consoleAutoScroll);

    ImGui::SameLine();
    consoleFilter.Draw("Filter", -60.0f);

    ImGui::Separator();

    ImGui::BeginChild("ConsoleScroll", ImVec2(0, 0), 0, ImGuiWindowFlags_HorizontalScrollbar);

    for (const std::string& line : getLogLines())
    {
        if (!consoleFilter.PassFilter(line.c_str()))
            continue;

        bool colored = true;
        if (ImStristr(line.c_str(), nullptr, "error", nullptr))
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        else if (ImStristr(line.c_str(), nullptr, "warning", nullptr))
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.3f, 1.0f));
        else
            colored = false;

        ImGui::TextUnformatted(line.c_str());

        if (colored)
            ImGui::PopStyleColor();
    }

    if (consoleAutoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);

    ImGui::EndChild();
    ImGui::End();
}

void ModuleEditor::updateFrameStats()
{
    float fps = app->getFPS();
    if (!std::isfinite(fps)) {
        fps = 0.0f;
    }
        

    float ms = ImGui::GetIO().DeltaTime * 1000.0f;

    fpsLog[historyOffset] = fps;
    msLog[historyOffset] = ms;
    historyOffset = (historyOffset + 1) % HISTORY_SIZE;
}

void ModuleEditor::drawConfiguration()
{
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.75f, vp->WorkPos.y), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x * 0.25f, vp->WorkSize.y * 0.7f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Configuration", &showConfig))
    {
        ImGui::End();
        return;
    }

    if (ImGui::CollapsingHeader("Application", ImGuiTreeNodeFlags_DefaultOpen))
    {
        int last = (historyOffset + HISTORY_SIZE - 1) % HISTORY_SIZE;

        char title[32];

        snprintf(title, sizeof(title), "Framerate %.1f", fpsLog[last]);
        ImGui::PlotHistogram("##framerate", fpsLog, HISTORY_SIZE, historyOffset, title, 0.0f, FLT_MAX, ImVec2(0, 100));

        snprintf(title, sizeof(title), "Milliseconds %.1f", msLog[last]);
        ImGui::PlotHistogram("##milliseconds", msLog, HISTORY_SIZE, historyOffset, title, 0.0f, FLT_MAX, ImVec2(0, 100));
    }

    ImGui::End();
}