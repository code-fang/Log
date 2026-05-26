# BitLog

BitLog 是一个 C++11 头文件日志库示例。项目实现了日志级别、日志消息封装、格式化模板、同步/异步日志器、多种日志落地方向，以及全局日志器管理。

代码整体偏学习型实现，适合用来理解日志系统的基本组成：前端线程负责构造日志消息，格式化后交给 sink 输出；异步模式下日志先进入缓冲区，再由后台线程批量落地。

## 目录结构

```text
.
├── bitlog.h       # 对外入口和便捷宏
├── level.hpp      # 日志级别定义
├── message.hpp    # 日志消息结构
├── format.hpp     # 日志格式化器
├── sink.hpp       # 日志落地方向
├── buffer.hpp     # 异步日志缓冲区
├── looper.hpp     # 异步后台消费线程
├── logger.hpp     # Logger、Builder、Manager 核心实现
├── util.hpp       # 时间、文件、目录工具
├── test.cpp       # 使用示例和压测代码
├── makefile       # 构建脚本
├── test           # 已生成的可执行文件
└── logfile/       # 日志输出目录
```

## 核心模块

| 文件 | 说明 |
| --- | --- |
| `level.hpp` | 定义 `DEBUG`、`INFO`、`WARNING`、`ERROR`、`FATAL`、`OFF` 等日志级别，并提供级别到字符串的转换。 |
| `message.hpp` | 定义 `LogMsg`，保存日志时间、级别、源文件、行号、线程 ID、logger 名称和正文。 |
| `format.hpp` | 定义 `Formatter` 和多个 `FormatItem`，将 `LogMsg` 按模板转换为最终日志字符串。 |
| `sink.hpp` | 定义日志落地接口 `LogSink`，并实现标准输出、普通文件、按大小滚动文件三种 sink。 |
| `buffer.hpp` | 定义异步日志缓冲区，默认 1 MB，小于 4 MB 时倍增扩容，超过后按 1 MB 增量扩容。 |
| `looper.hpp` | 定义 `AsyncLooper`，使用生产缓冲区、消费缓冲区、后台线程和条件变量完成异步写日志。 |
| `logger.hpp` | 定义同步/异步 logger、logger builder、全局 logger manager，是日志库的核心调度层。 |
| `bitlog.h` | 包装对外接口，提供 `getLogger`、`rootLogger` 和 `DEBUG`、`INFO` 等宏。 |
| `util.hpp` | 提供获取时间、判断文件存在、提取路径、递归创建目录等工具。 |

## 日志格式

默认格式化模板为：

```text
[%d{%H:%M:%S}][%t][%c][%f:%l][%p]%T%m%n
```

支持的格式符：

| 格式符 | 含义 |
| --- | --- |
| `%d{...}` | 时间，花括号中可传入 `strftime` 风格的时间格式，例如 `%H:%M:%S`。 |
| `%t` | 线程 ID。 |
| `%c` | logger 名称。 |
| `%f` | 源文件名。 |
| `%l` | 源码行号。 |
| `%p` | 日志级别。 |
| `%T` | 制表符。 |
| `%m` | 日志正文。 |
| `%n` | 换行。 |
| `%%` | 输出普通 `%` 字符。 |

示例：

```cpp
builder->buildFormatter("[%c][%f:%l]%m%n");
```

## 日志输出方式

### 标准输出

```cpp
builder->buildSink<bitlog::StdoutSink>();
```

### 普通文件

```cpp
builder->buildSink<bitlog::FileSink>("./logfile/app.log");
```

`FileSink` 会自动创建日志文件所在目录，并以追加模式写入。

### 按大小滚动文件

```cpp
builder->buildSink<bitlog::RollBySizeSink>("./logfile/roll-", 1024 * 1024);
```

当当前文件大小超过阈值后，会创建新文件。文件名由基础名、当前时间和递增编号组成。

## 同步与异步日志器

### 同步日志器

同步日志器 `SyncLogger` 在调用日志接口的线程中直接格式化并写入所有 sink。实现简单，适合日志量不大或调试场景。

```cpp
std::unique_ptr<bitlog::LoggerBuilder> builder(new bitlog::LocalLoggerBuilder());
builder->buildLoggerName("sync_logger");
builder->buildLoggerLevel(bitlog::LogLevel::value::DEBUG);
builder->buildSink<bitlog::StdoutSink>();
bitlog::Logger::ptr logger = builder->build();
```

### 异步日志器

异步日志器 `AsyncLogger` 调用日志接口时只把数据推入 `AsyncLooper` 的生产缓冲区，后台线程再批量写入 sink。

```cpp
std::unique_ptr<bitlog::LoggerBuilder> builder(new bitlog::GlobalLoggerBuilder());
builder->buildLoggerName("async_logger");
builder->buildLoggerLevel(bitlog::LogLevel::value::WARNING);
builder->buildFormatter("[%c][%f:%l]%m%n");
builder->buildLoggerType(bitlog::LoggerType::LOGGER_ASYNC);
builder->buildSink<bitlog::StdoutSink>();
builder->buildSink<bitlog::FileSink>("./logfile/async.log");
builder->build();
```

异步模式有两种策略：

| 类型 | 行为 |
| --- | --- |
| `ASYNC_SAFE` | 生产缓冲区空间不足时阻塞生产者，避免无限扩容。 |
| `ASYNC_UNSAFE` | 空间不足时继续扩容，减少阻塞但可能增加内存占用。 |

可以通过 builder 切换为非安全异步模式：

```cpp
builder->buildEnableUnSafeAsync();
```

## 对外接口

包含入口头文件：

```cpp
#include "bitlog.h"
```

获取全局 logger：

```cpp
bitlog::Logger::ptr logger = bitlog::getLogger("async_logger");
```

使用 logger 对象输出：

```cpp
logger->debug("%s", "debug message");
logger->info("user id: %d", 1001);
logger->warn("disk usage: %.2f%%", 91.5);
logger->error("open file failed: %s", "data.txt");
logger->fatal("fatal error code: %d", -1);
```

使用 root logger 宏：

```cpp
DEBUG("debug message");
INFO("hello %s", "bitlog");
WARN("warning");
ERROR("error");
FATAL("fatal");
```

这些宏会自动传入 `__FILE__` 和 `__LINE__`。

## 示例程序

`test.cpp` 当前创建了一个名为 `async_logger` 的全局异步日志器：

- 最低输出级别：`WARNING`
- 格式：`[%c][%f:%l]%m%n`
- 输出到标准输出
- 输出到 `./logfile/async.log`
- 循环写入 300000 条 `fatal` 日志用于测试吞吐和异步写入

构建：

```bash
make
```

等价编译命令：

```bash
g++ -o test test.cpp -std=c++11 -lpthread
```

运行：

```bash
./test
```

清理：

```bash
make clean
```

## 构建要求

- Linux 或类 Unix 环境
- g++
- make
- C++11
- pthread

代码中使用了 `vasprintf`、`localtime_r`、`mkdir`、`stat` 等接口，更适合在 Linux 环境下编译运行。

## 注意事项

- `logger.hpp` 中 `GlobalLoggerBuilder::build()` 当前会在构造异步 logger 后继续创建同步 logger 并覆盖返回值，实际注册到 `LoggerManager` 的可能是同步 logger；如果需要稳定使用异步 logger，建议检查该函数的分支逻辑。
- `bitlog.h` 中 `rootLogger` 函数声明带有一个未使用的 `name` 参数，但宏调用使用的是 `bitlog::rootLogger()`，这里可能需要统一接口。
- `LogLevel::toString` 返回 `char *`，字符串字面量更适合返回 `const char *`。
- `test` 是已经生成的可执行文件，重新构建后会被覆盖。
- 源码中部分中文注释在当前终端环境可能显示为乱码，不影响代码结构分析。
