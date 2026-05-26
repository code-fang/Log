#pragma once

// 定义日志消息类，进行日志中间信息的存储：
//  1.日志的输出时间
//  2.日志等级
//  3.源文件名称
//  4.源文件行号
//  5.线程ID
//  6.日志主体消息
//  7.日志器名称

#include <iostream>
#include <string>
#include <thread>
#include <memory>

#include "level.hpp"
#include "util.hpp"

namespace bitlog {
class LogMsg {
  public:
    time_t _ctime;          // 1.日志的输出时间
    LogLevel::value _level; // 2.日志等级
    std::string _file;      // 3.源文件名称
    size_t _line;           // 4.源文件行号
    std::thread::id _tid;   // 5.线程ID
    std::string _payload;   // 6.日志主体消息
    std::string _logger;    // 7.日志器名称

    LogMsg(LogLevel::value level,
           size_t line,
           const std::string file,
           const std::string logger,
           const std::string msg)
        : _ctime(util::Date::gettime()),
          _level(level),
          _file(file),
          _line(line),
          _tid(std::this_thread::get_id()),
          _logger(logger),
          _payload(msg) {}
};

} // namespace bitlog
