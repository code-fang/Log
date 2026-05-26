#pragma once

// 日志器模块
//  1.抽象日志器基类
//  2.派生子类：同步日志器、异步日志器

#define _GNU_SOURCE

#include <atomic>
#include <cstdarg>
#include <mutex>
#include <unordered_map>

#include "format.hpp"
#include "level.hpp"
#include "looper.hpp"
#include "sink.hpp"
#include "util.hpp"

namespace bitlog {

class Logger {
  public:
    using ptr = std::shared_ptr<Logger>;

    Logger(const std::string &logger_name, LogLevel::value level,
           Formatter::ptr &formatter, std::vector<LogSink::ptr> &sinks)
        : _logger_name(logger_name),
          _limit_level(level),
          _formatter(formatter),
          _sinks(sinks.begin(), sinks.end()) {}

    // 获取日志器名称
    const std::string &name() { return _logger_name; }

    // 完成构造日志消息对象过程并进行格式化，得到格式化后的日志消息字符串--然后进行输出
    void debug(const std::string &file, size_t line, const std::string &fmt, ...) {
        // 1.判断当前的日志是否达到了输出等级
        if (LogLevel::value::DEBUG < _limit_level) {
            return;
        }

        // 2.对fmt格式化字符串和不定参进行字符串组织，得到的日志消息的字符串
        va_list ap;
        va_start(ap, fmt);
        char *res;
        int ret = vasprintf(&res, fmt.c_str(), ap);
        if (ret == -1) {
            std::cout << "vasprintf failed" << std::endl;
            return;
        }
        va_end(ap);

        serialize(LogLevel::value::DEBUG, file, line, res);

        free(res);
    }

    void info(const std::string &file, size_t line, const std::string &fmt, ...) {
        // 1.判断当前的日志是否达到了输出等级
        if (LogLevel::value::INFO < _limit_level) {
            return;
        }

        // 2.对fmt格式化字符串和不定参进行字符串组织，得到的日志消息的字符串
        va_list ap;
        va_start(ap, fmt);
        char *res;
        int ret = vasprintf(&res, fmt.c_str(), ap);
        if (ret == -1) {
            std::cout << "vasprintf failed" << std::endl;
            return;
        }
        va_end(ap);

        serialize(LogLevel::value::INFO, file, line, res);

        free(res);
    }

    void warn(const std::string &file, size_t line, const std::string &fmt, ...) {
        // 1.判断当前的日志是否达到了输出等级
        if (LogLevel::value::WARNING < _limit_level) {
            return;
        }

        // 2.对fmt格式化字符串和不定参进行字符串组织，得到的日志消息的字符串
        va_list ap;
        va_start(ap, fmt);
        char *res;
        int ret = vasprintf(&res, fmt.c_str(), ap);
        if (ret == -1) {
            std::cout << "vasprintf failed" << std::endl;
            return;
        }
        va_end(ap);

        serialize(LogLevel::value::WARNING, file, line, res);

        free(res);
    }

    void error(const std::string &file, size_t line, const std::string &fmt, ...) {
        // 1.判断当前的日志是否达到了输出等级
        if (LogLevel::value::ERROR < _limit_level) {
            return;
        }

        // 2.对fmt格式化字符串和不定参进行字符串组织，得到的日志消息的字符串
        va_list ap;
        va_start(ap, fmt);
        char *res;
        int ret = vasprintf(&res, fmt.c_str(), ap);
        if (ret == -1) {
            std::cout << "vasprintf failed" << std::endl;
            return;
        }
        va_end(ap);

        serialize(LogLevel::value::ERROR, file, line, res);

        free(res);
    }

    void fatal(const std::string &file, size_t line, const std::string &fmt, ...) {
        // 1.判断当前的日志是否达到了输出等级
        if (LogLevel::value::FATAL < _limit_level) {
            return;
        }

        // 2.对fmt格式化字符串和不定参进行字符串组织，得到的日志消息的字符串
        va_list ap;
        va_start(ap, fmt);
        char *res;
        int ret = vasprintf(&res, fmt.c_str(), ap);
        if (ret == -1) {
            std::cout << "vasprintf failed" << std::endl;
            return;
        }
        va_end(ap);

        serialize(LogLevel::value::FATAL, file, line, res);

        free(res);
    }

  protected:
    void serialize(LogLevel::value level, const std::string &file, size_t line, char *str) {
        // 3.构造LogMsg对象
        LogMsg msg(level, line, file, _logger_name, str);

        // 4.通过格式化工具对LogMsg进行格式化，得到格式化后的日志字符串
        std::stringstream ss;
        _formatter->format(ss, msg);

        // 5.进行日志落地
        log(ss.str().c_str(), ss.str().size());
    }

    // 抽象接口完成真正的日志输出：同步/异步
    virtual void log(const char *data, size_t len) = 0;

  protected:
    std::mutex _mutex;
    std::string _logger_name;
    std::atomic<LogLevel::value> _limit_level;
    Formatter::ptr _formatter;
    std::vector<LogSink::ptr> _sinks;
};

// 同步日志器
class SyncLogger : public Logger {
  public:
    SyncLogger(const std::string &logger_name, LogLevel::value level,
               Formatter::ptr &formatter, std::vector<LogSink::ptr> &sinks)
        : Logger(logger_name, level, formatter, sinks) {}

  protected:
    void log(const char *data, size_t len) override {
        std::unique_lock<std::mutex> lock(_mutex);
        if (_sinks.empty())
            return;
        for (auto &sink : _sinks) {
            sink->log(data, len);
        }
    }
};

// 异步日志器
class AsyncLogger : public Logger {
  public:
    AsyncLogger(const std::string &logger_name,
                LogLevel::value level,
                Formatter::ptr &formatter,
                std::vector<LogSink::ptr> &sinks,
                AsyncType looper_type)
        : Logger(logger_name, level, formatter, sinks),
          _looper(std::make_shared<AsyncLooper>(std::bind(&AsyncLogger::realLog, this, std::placeholders::_1), looper_type)) {}

    void log(const char *data, size_t len) override {
        _looper->push(data, len);
    }

    void realLog(Buffer &buf) {
        if (_sinks.empty())
            return;
        for (auto &sink : _sinks) {
            sink->log(buf.begin(), buf.readAbleSize());
        }
    }

  private:
    AsyncLooper::ptr _looper;
};

enum class LoggerType {
    LOGGER_SYNC,
    LOGGER_ASYNC
};

// 使用建造者模式来建造日志器，不让用户直接去构造日志器
// 1.抽象一个日志器建造者类（完成日志器对象所需零部件的构建 & 日志器的构建）
//  1.设置日志器类型
//  2.将不同类型的日志器的创建放到同一日志器建造者类中完成

class LoggerBuilder {
  public:
    LoggerBuilder()
        : _logger_type(LoggerType::LOGGER_SYNC),
          _limit_level(LogLevel::value::DEBUG),
          _looper_type(AsyncType::ASYNC_SAFE) {}

    void buildLoggerType(LoggerType type) { _logger_type = type; }

    void buildEnableUnSafeAsync() { _looper_type = AsyncType::ASYNC_UNSAFE; }

    void buildLoggerName(const std::string &name) { _logger_name = name; }

    void buildLoggerLevel(LogLevel::value level) { _limit_level = level; }

    void buildFormatter(const std::string &pattern) {
        _formatter = std::make_shared<Formatter>(pattern);
    }

    template <typename SinkType, typename... Args>
    void buildSink(Args &&...args) {
        LogSink::ptr psink = SinkFactory::create<SinkType>(std::forward<Args>(args)...);
        _sinks.push_back(psink);
    }

    virtual Logger::ptr build() = 0;

  protected:
    AsyncType _looper_type;
    LoggerType _logger_type;
    std::string _logger_name;
    LogLevel::value _limit_level;
    Formatter::ptr _formatter;
    std::vector<LogSink::ptr> _sinks;
};

// 2.派生出具体的建造者类：局部日志器建造者、全局日志器建造者
class LocalLoggerBuilder : public LoggerBuilder {
  public:
    Logger::ptr build() override {
        assert(!_logger_name.empty());
        if (_formatter.get() == nullptr) {
            _formatter = std::make_shared<Formatter>();
        }
        if (_sinks.empty()) {
            buildSink<StdoutSink>();
        }
        if (_logger_type == LoggerType::LOGGER_ASYNC) {
            return std::make_shared<AsyncLogger>(_logger_name, _limit_level, _formatter, _sinks, _looper_type);
        }
        return std::make_shared<SyncLogger>(_logger_name, _limit_level, _formatter, _sinks);
    }
};

// 日志器管理器--懒汉单例模式
class LoggerManager {
  public:
    static LoggerManager &getInstance() {
        static LoggerManager eton;
        return eton;
    }

    void addLogger(Logger::ptr &logger) {
        if (hasLogger(logger->name()))
            return;
        std::unique_lock<std::mutex> lock(_mutex);
        _loggers.insert(std::make_pair(logger->name(), logger));
    }

    bool hasLogger(const std::string &name) {
        std::unique_lock<std::mutex> lock(_mutex);
        auto it = _loggers.find(name);
        if (it == _loggers.end()) {
            return false;
        }
        return true;
    }

    Logger::ptr getLogger(const std::string &name) {
        std::unique_lock<std::mutex> lock(_mutex);
        auto it = _loggers.find(name);
        if (it == _loggers.end()) {
            return Logger::ptr();
        }
        return it->second;
    }

    Logger::ptr rootLogger() {
        return _root_logger;
    }

  private:
    LoggerManager() {
        std::unique_ptr<bitlog::LoggerBuilder> builder(new bitlog::LocalLoggerBuilder());
        builder->buildLoggerName("root");
        _root_logger = builder->build();
        _loggers.insert(std::make_pair("root", _root_logger));
    }

  private:
    std::mutex _mutex;
    Logger::ptr _root_logger;
    std::unordered_map<std::string, Logger::ptr> _loggers;
};

// 全局日志器建造者
class GlobalLoggerBuilder : public LoggerBuilder {
  public:
    Logger::ptr build() override {
        assert(!_logger_name.empty());
        if (_formatter.get() == nullptr) {
            _formatter = std::make_shared<Formatter>();
        }
        if (_sinks.empty()) {
            buildSink<StdoutSink>();
        }
        Logger::ptr logger;
        if (_logger_type == LoggerType::LOGGER_ASYNC) {
            logger = std::make_shared<AsyncLogger>(_logger_name, _limit_level, _formatter, _sinks, _looper_type);
        }
        logger = std::make_shared<SyncLogger>(_logger_name, _limit_level, _formatter, _sinks);
        LoggerManager::getInstance().addLogger(logger);
        return logger;
    }
};

} // namespace bitlog