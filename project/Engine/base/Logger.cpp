#include "Logger.h"
#include <chrono>
#include <dinput.h>

namespace MyEngine::Logger {

void Log(const std::string& message)
{
    // Visual Studioの出力ウィンドウへ文字列を出力
    OutputDebugStringA(message.c_str());
}

void Log(std::ostream& os, const std::string& message)
{
    // ストリームへ改行付きで書き込み、出力ウィンドウにも出力
    os << message << std::endl;
    OutputDebugStringA(message.c_str());
}

}