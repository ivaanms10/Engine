#include "Globals.h"
#include "ModuleEditor.h"
#include "Application.h" 
#include "ModuleD3D12.h"

#include <shellapi.h>
#include <cstdio> 
#include <intrin.h> 
#include <cfloat>
#include <cstring>

constexpr const char* ENGINE_NAME = "Engine";
constexpr const char* ENGINE_DESCRIPTION = "A DirectX 12 game engine with an ImGui-based editor, built for a Master's degree in videogame development.";
constexpr const char* ENGINE_AUTHOR = "Ivan Morales Sanchez";
constexpr const char* ENGINE_LICENSE = "MIT License";

// Function to open a URL in the default web browser
static void openBrowser(const char* url)
{
    ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL);
}

// Function to check if a substring exists in a string (case-insensitive)
bool ModuleEditor::init()
{
    LOG("ModuleEditor init");
    queryHardwareInfo();
    return true;
}

// Function to render the editor UI
void ModuleEditor::render()
{
    updateFrameStats();
    drawDockSpace();
    drawMainMenuBar();

    if (showConsole) {drawConsole();}
    if (showConfig) { drawConfiguration();}
    if (showAbout) { drawAbout();}
    if (showDemo) { ImGui::ShowDemoWindow(&showDemo); }
}

// Function to handle pending window state changes after rendering
void ModuleEditor::postRender()
{
    if (pendingFullscreen){
        setFullscreen(fullscreen);
        pendingFullscreen = false;
    }
    if (pendingResizable){
        setResizable(resizable);
        pendingResizable = false;
    }
    if (pendingSize){
        setClientSize(winWidth, winHeight);
        pendingSize = false;
    }
}

// Function to draw the docking space for the editor UI
void ModuleEditor::drawDockSpace()
{
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
}

// Function to draw the main menu bar of the editor
void ModuleEditor::drawMainMenuBar()
{
    if (ImGui::BeginMainMenuBar()){
        if (ImGui::BeginMenu("File")){
            if (ImGui::MenuItem("Quit")) {
                PostQuitMessage(0);
            }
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
                openBrowser("https://github.com/ivaanms10/Engine");

            if (ImGui::MenuItem("Download latest"))
                openBrowser("https://github.com/ivaanms10/Engine");

            if (ImGui::MenuItem("Report a bug"))
                openBrowser("https://github.com/ivaanms10/Engine");

            if (ImGui::MenuItem("About"))
                showAbout = !showAbout;

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

// Function to draw the console window of the editor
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

    if (ImGui::Button("Clear")) {
        clearLogLines();
    }

    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &consoleAutoScroll);

    ImGui::SameLine();
    consoleFilter.Draw("Filter", -60.0f);

    ImGui::Separator();

    ImGui::BeginChild("ConsoleScroll", ImVec2(0, 0), 0, ImGuiWindowFlags_HorizontalScrollbar);

    for (const std::string& line : getLogLines())
    {
        if (!consoleFilter.PassFilter(line.c_str())) {
            continue;
        }


        bool colored = true;
        if (ImStristr(line.c_str(), nullptr, "error", nullptr)){
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        }
        else if (ImStristr(line.c_str(), nullptr, "warning", nullptr)) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.3f, 1.0f));
        }
        else {
            colored = false;
        }
        
        ImGui::TextUnformatted(line.c_str());

        if (colored) {
            ImGui::PopStyleColor();
        }
    }

    if (consoleAutoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
        ImGui::SetScrollHereY(1.0f);
    }

    ImGui::EndChild();
    ImGui::End();
}

// Function to update the frame statistics (FPS and milliseconds per frame)
void ModuleEditor::updateFrameStats()
{
    const ImGuiIO& io = ImGui::GetIO();

    fpsLog[historyOffset] = io.Framerate;
    msLog[historyOffset] = io.DeltaTime * 1000.0f;
    historyOffset = (historyOffset + 1) % HISTORY_SIZE;
}

// Function to draw the configuration window of the editor
void ModuleEditor::drawConfiguration()
{
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.75f, vp->WorkPos.y + ImGui::GetFrameHeight()), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x * 0.25f, vp->WorkSize.y * 0.7f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Configuration", &showConfig)){
        ImGui::End();
        return;
    }

    if (ImGui::CollapsingHeader("Application", ImGuiTreeNodeFlags_DefaultOpen)){
        const int last = (historyOffset + HISTORY_SIZE - 1) % HISTORY_SIZE;

        char title[32];

        snprintf(title, sizeof(title), "Framerate %.1f", fpsLog[last]);
        ImGui::PlotHistogram("##framerate", fpsLog.data(), HISTORY_SIZE, historyOffset, title, 0.0f, FLT_MAX, ImVec2(0, 100));

        snprintf(title, sizeof(title), "Milliseconds %.1f", msLog[last]);
        ImGui::PlotHistogram("##milliseconds", msLog.data(), HISTORY_SIZE, historyOffset, title, 0.0f, FLT_MAX, ImVec2(0, 100));
    }

    if (ImGui::CollapsingHeader("Window")) {
        drawWindowOptions();
    }

    if (ImGui::CollapsingHeader("Hardware")) {
        drawHardware();
    }

    ImGui::End();
}

// Function to draw the window options in the configuration window
void ModuleEditor::drawWindowOptions()
{
    if (!ImGui::IsAnyItemActive()){
        RECT rc;
        GetClientRect(hWnd, &rc);
        winWidth = rc.right - rc.left;
        winHeight = rc.bottom - rc.top;
    }

    ImGui::BeginDisabled(fullscreen);
    ImGui::SliderInt("Width", &winWidth, 640, 3840);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        pendingSize = true;
    }

    ImGui::SliderInt("Height", &winHeight, 480, 2160);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        pendingSize = true;
    }
    ImGui::EndDisabled();

    MONITORINFOEXA mi = {};
    mi.cbSize = sizeof(mi);
    DEVMODEA dm = {};
    dm.dmSize = sizeof(dm);

    HMONITOR monitor = MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
    if (GetMonitorInfoA(monitor, &mi) && EnumDisplaySettingsA(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm))
    {
        ImGui::Text("Refresh rate:");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "%lu Hz", dm.dmDisplayFrequency);
    }

    if (ImGui::Checkbox("Fullscreen", &fullscreen)) {
        pendingFullscreen = true;
    }

    ImGui::SameLine();
    ImGui::BeginDisabled(fullscreen);
    if (ImGui::Checkbox("Resizable", &resizable)) {
        pendingResizable = true;
    }
    ImGui::EndDisabled();
}

// Function to draw the hardware information in the configuration window
void ModuleEditor::drawHardware() const
{
    const ImVec4 yellow(1.0f, 1.0f, 0.0f, 1.0f);

    ImGui::Text("CPU:");
    ImGui::SameLine();
    ImGui::TextColored(yellow, "%s", cpuBrand.c_str());

    ImGui::Text("CPUs:");
    ImGui::SameLine();
    ImGui::TextColored(yellow, "%d logical processors", cpuCount);

    ImGui::Text("System RAM:");
    ImGui::SameLine();
    ImGui::TextColored(yellow, "%.1f GB", totalRamMB / 1024.0f);

    ImGui::Text("Caps:");
    ImGui::SameLine();
    ImGui::TextColored(yellow, "%s%s%s%s%s%s%s",
        IsProcessorFeaturePresent(PF_RDTSC_INSTRUCTION_AVAILABLE) ? "RDTSC, " : "",
        IsProcessorFeaturePresent(PF_MMX_INSTRUCTIONS_AVAILABLE) ? "MMX, " : "",
        IsProcessorFeaturePresent(PF_XMMI_INSTRUCTIONS_AVAILABLE) ? "SSE, " : "",
        IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE) ? "SSE2, " : "",
        IsProcessorFeaturePresent(PF_SSE3_INSTRUCTIONS_AVAILABLE) ? "SSE3, " : "",
        IsProcessorFeaturePresent(PF_AVX_INSTRUCTIONS_AVAILABLE) ? "AVX, " : "",
        IsProcessorFeaturePresent(PF_AVX2_INSTRUCTIONS_AVAILABLE) ? "AVX2" : "");

    ImGui::Separator();

    ImGui::Text("GPU:");
    ImGui::SameLine();
    ImGui::TextColored(yellow, "%s", gpuName.c_str());

    ImGui::Text("Vendor:");
    ImGui::SameLine();
    ImGui::TextColored(yellow, "0x%04X", gpuVendorId);
    ImGui::SameLine();
    ImGui::Text("Device:");
    ImGui::SameLine();
    ImGui::TextColored(yellow, "0x%04X", gpuDeviceId);

    ImGui::Text("Dedicated VRAM:");
    ImGui::SameLine();
    ImGui::TextColored(yellow, "%llu MB", dedicatedVramMB);

    DXGI_QUERY_VIDEO_MEMORY_INFO mem = {};
    IDXGIAdapter4* adapter = app->getD3D12()->getAdapter();
    if (adapter && SUCCEEDED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &mem)))
    {
        constexpr float MB = 1024.0f * 1024.0f;

        ImGui::Text("VRAM Budget:");
        ImGui::SameLine();
        ImGui::TextColored(yellow, "%.1f MB", mem.Budget / MB);

        ImGui::Text("VRAM Usage:");
        ImGui::SameLine();
        ImGui::TextColored(yellow, "%.1f MB", mem.CurrentUsage / MB);

        ImGui::Text("VRAM Available:");
        ImGui::SameLine();
        ImGui::TextColored(yellow, "%.1f MB", (mem.Budget > mem.CurrentUsage ? mem.Budget - mem.CurrentUsage : 0) / MB);

        ImGui::Text("VRAM Reserved:");
        ImGui::SameLine();
        ImGui::TextColored(yellow, "%.1f MB", mem.CurrentReservation / MB);
    }
}

// Function to query and store hardware information (CPU, RAM, GPU)
void ModuleEditor::queryHardwareInfo()
{
    int regs[4];
    char brand[49] = {};
    for (int i = 0; i < 3; ++i){
        __cpuid(regs, 0x80000002 + i);
        memcpy(brand + 16 * i, regs, 16);
    }
    cpuBrand = brand;
    size_t first = cpuBrand.find_first_not_of(' ');
    if (first != std::string::npos) {
        cpuBrand = cpuBrand.substr(first);
    }

    SYSTEM_INFO si;
    GetSystemInfo(&si);
    cpuCount = static_cast<int>(si.dwNumberOfProcessors);

    MEMORYSTATUSEX ms = {};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        totalRamMB = ms.ullTotalPhys / (1024 * 1024);
    }

    IDXGIAdapter4* adapter = app->getD3D12()->getAdapter();
    DXGI_ADAPTER_DESC3 desc = {};
    if (adapter && SUCCEEDED(adapter->GetDesc3(&desc)))
    {
        char name[256] = {};
        WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof(name), nullptr, nullptr);
        gpuName = name;
        gpuVendorId = desc.VendorId;
        gpuDeviceId = desc.DeviceId;
        dedicatedVramMB = desc.DedicatedVideoMemory / (1024 * 1024);
    }

    LOG("CPU: %s (%d logical processors)", cpuBrand.c_str(), cpuCount);
    LOG("RAM: %llu MB", totalRamMB);
    LOG("GPU: %s (%llu MB VRAM)", gpuName.c_str(), dedicatedVramMB);
}

// Function to set the window to fullscreen or windowed mode
void ModuleEditor::setFullscreen(bool enable)
{
    if (enable)
    {
        windowedStyle = GetWindowLongPtr(hWnd, GWL_STYLE);
        GetWindowRect(hWnd, &windowedRect);

        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        GetMonitorInfo(MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST), &mi);

        SetWindowLongPtr(hWnd, GWL_STYLE, windowedStyle & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(hWnd, HWND_TOP,mi.rcMonitor.left, mi.rcMonitor.top,mi.rcMonitor.right - mi.rcMonitor.left,mi.rcMonitor.bottom - mi.rcMonitor.top,SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    }
    else
    {
        SetWindowLongPtr(hWnd, GWL_STYLE, windowedStyle);
        SetWindowPos(hWnd, nullptr,windowedRect.left, windowedRect.top,windowedRect.right - windowedRect.left,windowedRect.bottom - windowedRect.top,SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOOWNERZORDER);
    }
}

// Function to set the window to be resizable or fixed size
void ModuleEditor::setResizable(bool enable)  const
{
    LONG_PTR style = GetWindowLongPtr(hWnd, GWL_STYLE);

    if (enable) {
        style |= (WS_THICKFRAME | WS_MAXIMIZEBOX);
    }
    else {
        style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }

    SetWindowLongPtr(hWnd, GWL_STYLE, style);
    SetWindowPos(hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

// Function to set the client area size of the window
void ModuleEditor::setClientSize(int width, int height) const
{
    RECT rc = { 0, 0, width, height };
    AdjustWindowRect(&rc, static_cast<DWORD>(GetWindowLongPtr(hWnd, GWL_STYLE)), FALSE);

    SetWindowPos(hWnd, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOMOVE | SWP_NOZORDER);
}

// Function to draw the "About" window of the editor
void ModuleEditor::drawAbout()
{
    ImGui::SetNextWindowSize(ImVec2(520, 0), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("About", &showAbout, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::End();
        return;
    }

    ImGui::Text("%s", ENGINE_NAME);
    ImGui::TextWrapped("%s", ENGINE_DESCRIPTION);

    ImGui::Separator();

    ImGui::Text("Author:");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "%s", ENGINE_AUTHOR);

    ImGui::Separator();
    ImGui::Text("Libraries");

    char imguiVersion[32];
    snprintf(imguiVersion, sizeof(imguiVersion), "%s", IMGUI_VERSION);

    char dxmathVersion[32];
    snprintf(dxmathVersion, sizeof(dxmathVersion), "%d.%02d", DIRECTX_MATH_VERSION / 100, DIRECTX_MATH_VERSION % 100);

    struct Library { const char* name; const char* version; const char* url; };
    const Library libraries[] =
    {
        { "Dear ImGui (docking)", imguiVersion,   "https://github.com/ocornut/imgui" },
        { "DirectXMath",          dxmathVersion,  "https://github.com/microsoft/DirectXMath" },
        { "DirectX 12 / DXGI",    "Windows SDK",  "https://learn.microsoft.com/windows/win32/direct3d12" },
        { "DirectXTK (SimpleMath)", "provided by course",          "https://github.com/microsoft/DirectXTK12" },
        { "DirectXTex",           "194",            "https://github.com/microsoft/DirectXTex" },   
        { "ImGuizmo",             "1.91.3 WIP",            "https://github.com/CedricGuillemet/ImGuizmo" },
        { "debug_draw",           "header-only",            "https://github.com/glampert/debug-draw" },
    };

    if (ImGui::BeginTable("libraries", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV))
    {
        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("Version", ImGuiTableColumnFlags_WidthFixed, 120.0f);

        for (const Library& lib : libraries)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextLinkOpenURL(lib.name, lib.url);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(lib.version);
        }

        ImGui::EndTable();
    }

    ImGui::Separator();

    ImGui::Text("License:");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "%s", ENGINE_LICENSE);

    ImGui::End();
}