#include "buffer.hpp"
#include "format.hpp"
#include "level.hpp"
#include "logger.hpp"
#include "message.hpp"
#include "sink.hpp"
#include "util.hpp"

#include "bitlog.h"

void test_log() {
    bitlog::Logger::ptr logger = bitlog::LoggerManager::getInstance().getLogger("async_logger");

    logger->debug( "%s", "测试日志");
    logger->info("%s", "测试日志");
    logger->warn( "%s", "测试日志");
    logger->error( "%s", "测试日志");
    logger->fatal( "%s", "测试日志");

    size_t cursize = 0, count = 0;
    while (count < 300000) {
        logger->fatal("测试日志-%d", count++);
        cursize += 20;
    }
}

int main() {

    // std::ifstream ifs("./logfile/test.log", std::ios::binary);
    // if (ifs.is_open() == false)
    //     return -1;
    // ifs.seekg(0, std::ios::end);
    // size_t fsize = ifs.tellg();
    // ifs.seekg(0, std::ios::beg);
    // std::string body;
    // body.resize(fsize);
    // ifs.read(&body[0], fsize);
    // if (ifs.good() == false)
    //     return -1;
    // ifs.close();

    // bitlog::Buffer buffer;
    // for (int i = 0; i < body.size(); i++) {
    //     buffer.push(&body[i], 1);
    // }
    // std::ofstream ofs("./logfile/tmp.log", std::ios::binary);
    // size_t rsize = buffer.readAbleSize();
    // for (int i = 0; i < rsize; i++) {
    //     ofs.write(buffer.begin(), 1);
    //     buffer.moveReader(1);
    // }

    // std::string logger_name = "sync_logger";
    // bitlog::LogLevel::value limit = bitlog::LogLevel::value::WARNING;
    // bitlog::Formatter::ptr fmt(new bitlog::Formatter("[%d{%H:%M:%S}][%c][%f:%l][%p]%m%n)"));
    // bitlog::LogSink::ptr stdout_lsp = bitlog::SinkFactory::create<bitlog::StdoutSink>();
    // bitlog::LogSink::ptr file_lsp = bitlog::SinkFactory::create<bitlog::FileSink>("./logfile/test.log");
    // bitlog::LogSink::ptr roll_lsp = bitlog::SinkFactory::create<bitlog::RollBySizeSink>("./logfile/roll-", 1024 * 1024);
    // std::vector<bitlog::LogSink::ptr> sinks = {stdout_lsp, file_lsp, roll_lsp};
    // bitlog::Logger::ptr logger(new bitlog::SyncLogger(logger_name, limit, fmt, sinks));

    std::unique_ptr<bitlog::LoggerBuilder> builder(new bitlog::GlobalLoggerBuilder());
    builder->buildLoggerName("async_logger");
    builder->buildLoggerLevel(bitlog::LogLevel::value::WARNING);
    builder->buildFormatter("[%c][%f:%l]%m%n");
    builder->buildLoggerType(bitlog::LoggerType::LOGGER_ASYNC);
    builder->buildSink<bitlog::StdoutSink>();
    builder->buildSink<bitlog::FileSink>("./logfile/async.log");
    builder->build();

    test_log();

    // logger->debug(__FILE__, __LINE__, "%s", "测试日志");
    // logger->info(__FILE__, __LINE__, "%s", "测试日志");
    // logger->warn(__FILE__, __LINE__, "%s", "测试日志");
    // logger->error(__FILE__, __LINE__, "%s", "测试日志");
    // logger->fatal(__FILE__, __LINE__, "%s", "测试日志");

    // size_t cursize = 0, count = 0;
    // while (count < 300000) {
    //     logger->fatal(__FILE__, __LINE__, "测试日志-%d", count++);
    //     cursize += 20;
    // }

    // bitlog::LogMsg msg(bitlog::LogLevel::value::INFO, 53, "main.c", "root", "ceshi");
    // bitlog::Formatter fmt;
    // std::string str = fmt.format(msg);

    // bitlog::LogSink::ptr stdout_lsp = bitlog::SinkFactory::create<bitlog::StdoutSink>();
    // bitlog::LogSink::ptr file_lsp = bitlog::SinkFactory::create<bitlog::FileSink>("./logfile/test.log");
    // bitlog::LogSink::ptr roll_lsp = bitlog::SinkFactory::create<bitlog::RollBySizeSink>("./logfile/roll-", 1024 * 1024);

    // stdout_lsp->log(str.c_str(), str.size());
    // file_lsp->log(str.c_str(), str.size());

    // size_t cursize = 0;
    // size_t count = 0;
    // while (cursize < 1024 * 1024 * 5) {
    //     std::string tmp = str + std::to_string(count++);
    //     roll_lsp->log(tmp.c_str(), tmp.size());
    //     cursize += tmp.size();
    // }

    return 0;
}