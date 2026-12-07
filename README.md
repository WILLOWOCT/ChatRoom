# 多线程聊天室（实验四）

基于 Qt 6 / Qt 网络模块的多用户聊天室，东莞理工学院《Qt 应用程序开发》实验四。
学号：2024414290114　姓名：赖柳燕

## 功能
- **C/S 模型**： server（QTcpServer）负责监听与转发，client（QTcpSocket）负责连接与收发
- **多线程**：每个客户端连接由独立 QThread 中的 ClientWorker 处理，互不阻塞
- **线程同步**：QMutex 保护共享用户列表，QSemaphore 限制最大并发连接（30）
- **JSON 协议**：login / message / newuser / userlist / logout / error，以换行分隔解决 TCP 粘包
- **消息广播**：任一客户端发言广播到所有在线成员，带发送者
- **用户列表**：登录/退出实时同步到所有客户端，昵称查重
- **异常提示**：连接失败、服务器断开、昵称重复均有提示
- （选做）私聊、线程池未实现，核心功能完整

## 构建
用 Qt Creator 打开 `ChatRoom.pro`（subdirs，含 server/client），或命令行：

```bash
# 服务器
cd server && qmake server.pro && mingw32-make
# 客户端
cd client && qmake client.pro && mingw32-make
```

运行：先启动 `server/release/ChatServer.exe` 并点“启动服务器”（端口 2323），
再运行多个 `client/release/ChatClient.exe`，填 127.0.0.1 / 2323 / 不同昵称登录。

## 代码结构
| 文件 | 说明 |
| --- | --- |
| ChatRoom.pro | subdirs 工程入口 |
| server/server.cpp/.h | 服务器主窗口：监听、线程管理、广播、用户列表（QMutex） |
| server/clientworker.cpp/.h | 单客户端工作对象（运行于独立线程）：socket 收发、JSON 解码 |
| client/loginwidget.cpp/.h/.ui | 登录窗口：IP / 端口 / 昵称 |
| client/chatwindow.cpp/.h/.ui | 聊天窗口：消息区、用户列表、JSON 解析 |

## 测试
`test_chat.py` 用 Python 模拟 3 个 TCP 客户端走完整协议（登录/广播/退出/重名/断线），9 项断言全部通过。
