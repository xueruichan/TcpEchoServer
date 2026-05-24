# TcpEchoServer: 高并发 C++11 网络基础框架

![C++](https://img.shields.io/badge/C++-11-blue.svg) ![Build](https://img.shields.io/badge/build-CMake-brightgreen.svg) ![Platform](https://img.shields.io/badge/platform-Linux-lightgrey.svg)

## 1. 项目简介

本项目是一个基于现代 C++ (C++11) 和 Linux Socket API 开发的轻量级、高并发 TCP 服务端程序。项目从传统的“一客一线程 (One Thread Per Client)”模型深度演进，自主实现了**并发工作线程池 (ThreadPool)** 与**无阻塞异步日志系统 (AsyncLogger)**。

通过引入经典的生产者-消费者模型，本项目成功实现了网络连接接入、业务逻辑处理与磁盘 I/O 的物理级解耦。有效解决了极端并发场景下的线程频繁创建开销、内存暴涨 (OOM) 以及磁盘 I/O 阻塞问题，具备工业级后端基础设施的架构雏形。

## 2. 核心特性与技术亮点

*   **高性能并发调度 (Thread Pool):** 预先分配并托管固定数量的工作线程，彻底消除高并发下的线程频繁创建/销毁开销。基于 `std::mutex` 和 `std::condition_variable` 实现线程安全的任务窃取与条件阻塞，榨干 CPU 算力。
*   **极低延迟的异步日志 (Async Logging):** 业务线程仅负责日志的组装并将其推入内存阻塞队列，由独立的后台专职线程负责磁盘落盘 (`flush`) 操作。保障网络收发主干道畅通无阻，实现极低延迟。
*   **优雅的异常与生命周期管理:** 
    *   采用 RAII 机制管理锁资源 (`std::unique_lock`) 与文件流，确保安全析构。
    *   引入 `SO_REUSEADDR` 端口复用机制，完美规避服务端异常重启时因 `TIME_WAIT` 状态导致的 `Address already in use` 端口占用问题。
*   **现代化工程架构 (Modern CMake):** 严格遵守声明 (`.h`) 与实现 (`.cpp`) 分离原则。全面引入 CMake 构建系统，实践“外部构建 (Out-of-source build)”，实现源码目录与二进制编译产物的绝对隔离，极大提升了工程的可维护性与扩展性。

## 3. 目录结构

```text
tcp_echo_server/
├── CMakeLists.txt        # CMake 自动化构建配置文件
├── bin/                  # 可执行文件统一输出目录 (由 CMake 自动路由)
├── build/                # 外部构建临时工作目录
├── include/              # 头文件目录 (对外暴露的接口声明)
│   ├── AsyncLogger.h     # 异步日志模块声明
│   ├── BlockingQueue.h   # 线程安全阻塞队列模板实现
│   ├── TcpServer.h       # TCP 服务端核心逻辑与架构声明
│   └── ThreadPool.h      # 线程池模块声明
├── src/                  # 源代码目录 (核心业务模块实现)
│   ├── AsyncLogger.cpp   # 异步日志后台刷盘逻辑实现
│   ├── TcpServer.cpp     # 网络收发、任务分发与端口复用实现
│   └── ThreadPool.cpp    # 线程池生命周期管理与消费逻辑实现
└── main.cpp              # 服务端主程序入口
```

## 4. 编译与运行指南

本项目采用 CMake 进行自动化构建，专为 Linux 环境设计。请确保您的系统已安装 `g++` 编译器与 `cmake` 构建工具。

### 4.1 编译项目

本项目强烈建议使用外部构建（Out-of-source build）以保持源码目录的绝对整洁。请在项目根目录下依次执行以下命令：

```bash
# 1. 创建并进入独立的构建目录
mkdir build && cd build

# 2. 读取 CMakeLists.txt，生成底层 Makefile
cmake ..

# 3. 执行编译 (支持多核并发编译，例如使用 make -j4)
make
```

### 4.2 运行服务与测试

编译顺利完成后，可执行文件 `TcpServer_test` 将被 CMake 自动投递至项目根目录的 `bin` 文件夹中。

```bash
# 1. 退回项目根目录并启动服务端
cd ..
./bin/TcpServer_test

# 2. 在新的终端窗口中，使用 netcat (nc) 模拟多个客户端发起并发测试
nc 127.0.0.1 8888
```

运行结束后，系统将在项目根目录下自动生成 `server_log.txt` 日志文件。您可以查看该文件，以验证多线程并发环境下的线程 ID 调度轨迹与日志记录的完整性。