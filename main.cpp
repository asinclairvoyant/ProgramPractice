#include "calender.h"

#include <thread>

#ifdef _WIN32
    #include <winsock2.h>
    #include <windows.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <arpa/inet.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
#endif

const int PORT = 7777;

void init_network() {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
}

void start_server() {
    init_network();
    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) return;

    // 允许端口复用
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "绑定端口失败，可能后台已有进程在运行！\n";
        return;
    }

    if (listen(server_fd, 3) == SOCKET_ERROR) return;

    // 模拟进入后台（如果是 Windows 可以配合前面说的 WinMain 或 ShowWindow）
    std::cout << "日历服务已成功在后台启动，监听端口: " << PORT << "...\n";
    
    // 打开一个本地日志，用来证明后台确实收到了数据
    std::ofstream log_file("calendar_backend.log", std::ios::app);

    char buffer[1024] = {0};
    while (true) {
        sockaddr_in client_addr;
        int addr_len = sizeof(client_addr);
        SOCKET client_fd = accept(server_fd, (sockaddr*)&client_addr, &addr_len);
        
        if (client_fd != INVALID_SOCKET) {
            // 读取客户端发来的指令
            memset(buffer, 0, 1024);
            int valread = recv(client_fd, buffer, 1024, 0);
            if (valread > 0) {
                std::string msg(buffer);
                
                // 处理 "add" 指令
                if (msg.rfind("ADD:", 0) == 0) {
                    std::string task = msg.substr(4);
                    calendar_tasks.push_back(task); // 添加到日历
                    
                    // 写入日志记录
                    log_file << "[后台通知] 成功添加日程: " << task << "\n";
                    log_file.flush();

                    // 回应客户端
                    std::string reply = "SUCCESS";
                    send(client_fd, reply.c_str(), reply.size(), 0);
                }
            }
            closesocket(client_fd);
        }
    }
    closesocket(server_fd);
}

void send_command(const std::string& cmd) {
    init_network();
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) return;

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

    if (connect(sock, (sockaddr*)&serv_addr, sizeof(serv_addr)) == SOCKET_ERROR) {
        std::cerr << "错误：无法连接到日历后台进程。请先运行 'main run' 启动它。\n";
        return;
    }

    // 发送数据
    send(sock, cmd.c_str(), cmd.size(), 0);

    // 接收服务器回应
    char buffer[1024] = {0};
    recv(sock, buffer, 1024, 0);
    std::cout << "接收到后台回应: " << buffer << std::endl;

    closesocket(sock);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "使用方法:\n"
                  << "  main run          -> 启动日历后台服务\n"
                  << "  main add [日程内容] -> 向后台添加一条日程\n";
        return 1;
    }

    std::string action = argv[1];

    if (action == "run") {
        // 执行后台服务函数
        start_server();
    } 
    else if (action == "add") {
        if (argc < 3) {
            std::cout << "错误：请提供日程内容。例如: main add 开会\n";
            return 1;
        }
        // 拼接用户输入的日程内容
        std::string task = argv[2];
        
        // 拼接成发送协议，如 "ADD:晚上八点看电影"
        std::string cmd = "ADD:" + task; 
        
        // 执行客户端发送函数
        send_command(cmd);
    } 
    else {
        std::cout << "未知参数。\n";
    }

    return 0;
}
/*
int main() {

    if (daemon(0, 0) == -1) {
        std::cerr << "Failed to start background program." << std::endl;
        return 1;
    }

    // ------- 走到这里，程序已经成功隐身到后台了！ -------
    
    // 此时 cout 已经失效，我们只能通过写文件来证明它在后台运行
    std::ofstream log_file("/tmp/my_backend.log", std::ios::app);
    while (true) {
        log_file << "我在后台默默运行着...\n";
        log_file.flush();
        sleep(5); // 每 5 秒写一次
    }

    return 0;
}*/