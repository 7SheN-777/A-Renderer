#pragma once

#include <Windows.h>
#include <sstream>
#include <string>
//简易的调试日志输出函数，使用OutputDebugStringA输出到调试器
template<typename... Args>
inline void Log(Args&&... args)
{
    std::ostringstream oss;

    (oss << ... << args);
    oss << '\n';

    const std::string message = oss.str();
    OutputDebugStringA(message.c_str());
}