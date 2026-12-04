#include "Globals.h"
#include "ModuleEditor.h"

#include <shellapi.h>

static void openBrowser(const char* url)
{
    ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL);
}

void ModuleEditor::render()
{
    drawDockSpace();
    drawMainMenuBar();

    if (showDemo)
        ImGui::ShowDemoWindow(&showDemo);
}

void ModuleEditor::drawDockSpace()
{
    // PassthruCentralNode: el hueco central del dock queda transparente
    // y se sigue viendo la escena 3D detrás.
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

        if (ImGui::BeginMenu("Help"))
        {
            if (ImGui::MenuItem("Gui Demo"))
                showDemo = !showDemo;

            // Cambia estas URLs por las de tu repositorio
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