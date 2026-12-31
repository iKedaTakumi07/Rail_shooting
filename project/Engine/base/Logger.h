#pragma once
#include <ostream>
#include <string>

namespace MyEngine::Logger {

/// <summary>
/// デバッグ出力ウィンドウへログ文字列を出力する
/// </summary>
/// <param name="message">出力するログメッセージ</param>
void Log(const std::string& message);

/// <summary>
/// 指定された出力ストリームおよびデバッグ出力ウィンドウへログ文字列を出力する
/// </summary>
/// <param name="os">出力先ストリーム</param>
/// <param name="message">出力するログメッセージ</param>
void Log(std::ostream& os, const std::string& message);

}