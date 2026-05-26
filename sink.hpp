#pragma once

// 日志落地模块
//  1.抽象落地基类
//  2.派生子类（根据不同的落地方向进行派生）
//  3.使用工厂模式进行创建与表示的分离

#include <cassert>
#include <fstream>
#include <memory>
#include <sstream>

#include "util.hpp"

namespace bitlog {

class LogSink {
  public:
    using ptr = std::shared_ptr<LogSink>;
    LogSink() {}
    virtual ~LogSink() {}
    virtual void log(const char *data, size_t len) = 0;
};

// 落地方向：标准输出
class StdoutSink : public LogSink {
  public:
    // 将日志消息写入到标准输出
    void log(const char *data, size_t len) override {
        std::cout.write(data, len);
    }
};

// 落地方向：指定文件
class FileSink : public LogSink {
  public:
    // 构造时传入文件名，并打开文件，将操作句柄管理起来
    FileSink(const std::string &pathname) : _pathname(pathname) {
        // 1.创建日志文件所在目录
        util::File::createDirectory(util::File::path(pathname));
        // 2.创建并打开日志文件
        _ofs.open(pathname, std::ios::binary | std::ios::app);
        assert(_ofs.is_open());
    }
    // 将日志消息写入到指定文件
    void log(const char *data, size_t len) override {
        _ofs.write(data, len);
        assert(_ofs.good());
    }

  private:
    std::string _pathname;
    std::ofstream _ofs;
};

// 落地方向：滚动文件（以大小进行滚动）
class RollBySizeSink : public LogSink {
  public:
    // 构造时传入文件名，并打开文件，将操作句柄管理起来
    RollBySizeSink(const std::string &basename, size_t max_size)
        : _basename(basename),
          _max_fsize(max_size),
          _cur_fsize(0),
          _name_count(0) {
        std::string pathname = createNewFile();
        // 1.创建日志文件所在目录
        util::File::createDirectory(util::File::path(pathname));
        // 2.创建并打开日志文件
        _ofs.open(pathname, std::ios::binary | std::ios::app);
        assert(_ofs.is_open());
    }

    // 将日志消息写入到指定文件 -- 写入前判断文件大小，超过了最大值需切换文件
    void log(const char *data, size_t len) override {
        if (_cur_fsize > _max_fsize) {
            _ofs.close(); // 关闭上一个文件
            _cur_fsize = 0;
            std::string pathname = createNewFile();
            _ofs.open(pathname, std::ios::binary | std::ios::app);
            assert(_ofs.is_open());
        }
        _ofs.write(data, len);
        assert(_ofs.good());
        _cur_fsize += len;
    }

  private:
    // 进行大小判断，超过指定大小则创建新文件
    std::string createNewFile() {
        // 获取系统时间，以时间构建文件名
        time_t t = util::Date::gettime();
        struct tm lt;
        localtime_r(&t, &lt);
        std::stringstream filename;
        filename << _basename << lt.tm_year + 1900 << "-" << lt.tm_mon + 1 << "-" << lt.tm_mday
                 << "-" << lt.tm_hour << ":" << lt.tm_min << ":" << lt.tm_sec
                 << "-" << _name_count++ << ".log";
        return filename.str();
    }

  private:
    std::string _basename; // 基础文件名
    size_t _name_count;
    std::ofstream _ofs;
    size_t _max_fsize; // 文件最大值
    size_t _cur_fsize; // 文件当前大小
};

class SinkFactory {
  public:
    template <typename SinkType, typename... Args>
    static LogSink::ptr create(Args &&...args) {
        return std::make_shared<SinkType>(std::forward<Args>(args)...);
    }
};

} // namespace bitlog