#pragma once

// 实现异步工作器

#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

#include "buffer.hpp"

namespace bitlog {

using Functor = std::function<void(Buffer &)>;

enum class AsyncType {
    ASYNC_SAFE,  // 安全状态，表示缓冲区满了则阻塞
    ASYNC_UNSAFE // 非安全状态，表示缓冲区满了就进行扩容
};

class AsyncLooper {
  public:
    using ptr = std::shared_ptr<AsyncLooper>;
    AsyncLooper(const Functor &cb, AsyncType loop_type = AsyncType::ASYNC_SAFE)
        : _stop(false),
          _looper_type(loop_type),
          _thread(std::thread(&AsyncLooper::threadEntry, this)),
          _callBack(cb) {}

    ~AsyncLooper() { stop(); }
    void stop() {
        _stop = true;
        _cond_con.notify_all(); // 唤醒工作线程
        _thread.join();         // 等待工作线程退出
    }

    void push(const char *data, size_t len) {
        std::unique_lock<std::mutex> lock(_mutex);
        // 条件变量空值，若缓冲区剩余空间大小大于数据长度，则可以添加数据
        if (_looper_type == AsyncType::ASYNC_SAFE)
            _cond_pro.wait(lock, [&]() { return _pro_buf.writeAbleSize() >= len; });
        // 能够走下来代表满足了条件，可以向缓冲区添加数据
        _pro_buf.push(data, len);
        // 唤醒消费者对缓冲区中的数据进行处理
        _cond_con.notify_one();
    }

  private:
    // 线程入口函数 -- 对消费缓冲区中的数据进行处理，
    // 处理完毕后，初始化缓冲区，交换缓冲区
    void threadEntry() {
        while (1) {

            {
                // 1.判断生产缓冲区有没有数据，有则交换，无则阻塞
                std::unique_lock<std::mutex> lock(_mutex);
                // 退出标志被设置，且生产缓冲区已无数据
                if (_stop && _pro_buf.empty())
                    break;
                _cond_con.wait(lock, [&]() { return _stop || !_pro_buf.empty(); });
                _con_buf.swap(_pro_buf);

                // 2.唤醒生产者
                if (_looper_type == AsyncType::ASYNC_SAFE)
                    _cond_pro.notify_all();
            }

            // 3.被唤醒后，对消费缓冲区进行数据处理
            _callBack(_con_buf);

            // 4.初始化消费缓冲区
            _con_buf.reset();
        }
    }

  private:
    AsyncType _looper_type;
    std::atomic<bool> _stop; // 工作器是否停止
    Buffer _pro_buf;         // 生产缓冲区
    Buffer _con_buf;         // 消费缓冲区
    std::mutex _mutex;
    std::condition_variable _cond_pro; // 生产区条件变量
    std::condition_variable _cond_con; // 消费区条件变量
    std::thread _thread;
    Functor _callBack; // 回调函数
};

} // namespace bitlog