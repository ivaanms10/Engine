#include "Globals.h"

#include <filesystem>

static const size_t MAX_LOG_LINES = 1000;

static std::deque<std::string>& logBuffer()
{
	static std::deque<std::string> lines;
	return lines;
}

const std::deque<std::string>& getLogLines()
{
	return logBuffer();
}

void clearLogLines()
{
	logBuffer().clear();
}

void log(const char file[], int line, const char* format, ...)
{
	static char tmp_string[4096];
	static char tmp_string2[4096];
	static va_list  ap;

	// Construct the string from variable arguments
	va_start(ap, format);
	vsprintf_s(tmp_string, 4095, format, ap);
	va_end(ap);
	sprintf_s(tmp_string2, 4095, "\n%s(%d) : %s", file, line, tmp_string);
	OutputDebugStringA(tmp_string2);

	std::string message(tmp_string);
	while (!message.empty() && (message.back() == '\n' || message.back() == '\r')) {
		message.pop_back();
	}
		

	std::deque<std::string>& buffer = logBuffer();
	buffer.push_back(std::move(message));

	while (buffer.size() > MAX_LOG_LINES) {
		buffer.pop_front();
	}
		
}

std::wstring getResourcePath(const wchar_t* relativePath)
{
	namespace fs = std::filesystem;

	wchar_t exePath[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, exePath, MAX_PATH);

	std::error_code error;

	for (fs::path dir = fs::path(exePath).parent_path(); !dir.empty(); dir = dir.parent_path())
	{
		const fs::path direct = dir / relativePath;
		if (fs::exists(direct, error)) {
			return direct.wstring();
		}

		const fs::path inGame = dir / L"Game" / relativePath;
		if (fs::exists(inGame, error)) {
			return inGame.wstring();
		}

		if (dir == dir.parent_path()) {
			break;
		}
	}

	LOG("Resource not found: %ls", relativePath);
	return relativePath;                  
}