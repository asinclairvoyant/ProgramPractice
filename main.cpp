#include "calender.h"
#include "loginSys.h"
#include "lib/Reminder.h"
#include "lib/Logger.h"
#include <algorithm>
#include <charconv>
#include <future>
#include <thread>
#include <chrono>
#include <sstream>
#include <optional>
#include <filesystem>
#include <atomic>
namespace fs = filesystem;

#ifdef _WIN32
#include <winsock2.h>   
#include <windows.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#define SOCKET int
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#define closesocket close
#endif

const int PORT = 7777;
extern string EXE_DIR;

void init_network() {
    #ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    #endif
}

void linux_daemon() {
    #ifndef _WIN32
    if (daemon(0, 0) == -1) {
        cerr << "Failed to start backend process.\n";
        return;
    }
    // This may not be printed?
    LOG() << "Calender launched in backend with port " << PORT << ".\n";
    #endif
}

using namespace chrono;

bool isValidDateTime(const string& date, const string& time) {
    stringstream dateStream(date);
    year_month_day ymd;
    from_stream(dateStream, "%Yy/%m/%d", ymd);
    if (dateStream.fail() || !ymd.ok() || dateStream.rdbuf()->in_avail() != 0) {
        return false;
    }

    size_t colon = time.find(':');
    if (colon == string::npos || colon == 0 || colon == time.size() - 1
        || time.find(':', colon + 1) != string::npos) {
        return false;
    }

    int hour;
    int minute;
    const char* hourBegin = time.data();
    const char* hourEnd = time.data() + colon;
    const char* minuteBegin = hourEnd + 1;
    const char* minuteEnd = time.data() + time.size();
    auto [hourPtr, hourError] = from_chars(hourBegin, hourEnd, hour);
    auto [minutePtr, minuteError] = from_chars(minuteBegin, minuteEnd, minute);

    return hourError == errc{} && minuteError == errc{}
        && hourPtr == hourEnd && minutePtr == minuteEnd
        && hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

optional<SOCKET> socketSetup() {
    init_network();
    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET)
        return nullopt;
#ifdef _WIN32
    // SO_REUSEADDR permits duplicate listeners on Windows. Multiple Calender
    // servers would then return different in-memory task lists.
    BOOL exclusive = TRUE;
    setsockopt(server_fd, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
        reinterpret_cast<const char*>(&exclusive), sizeof(exclusive));
#else
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#endif
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    if (::bind(server_fd, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        cerr << "Port binding failed. There could be existed server.\n";
        LOG() << "[SERVER] Port binding failed.\n";
        return nullopt;
    }
    if (listen(server_fd, 3) == SOCKET_ERROR)
        return nullopt;
    LOG() << "[SERVER] Socket setup succeeded.\n";
    return server_fd;
}

void addTask(string username, string msg, map<int, unique_ptr<ReminderTask>>& timer_manager, string& reply) {
    LOG() << "[SERVER] Add task.\n";
    string content = msg.substr(8);
    auto unified_view = content | views::transform([](char c) {
        if (c == ':') return ' ';
        return c;
        });
    auto parts = unified_view | views::split(' ');
    vector<string> result;
    for (auto&& part : parts) {
        result.emplace_back(part.begin(), part.end());
    }
    if (result.size() != 9) {
        LOG() << "[SERVER] Task addition message process failed.\n";
    }
    stringstream ss1(result[1]);
    year_month_day ymd1;
    from_stream(ss1, "%Yy/%m/%d", ymd1);

    PRIORITY pri;
    if (result[4] == "*") pri = PRIORITY::MID;
    else {
        auto priorityIt = find(PRIORITY_NAMES, end(PRIORITY_NAMES), result[4]);
        if (priorityIt == end(PRIORITY_NAMES)) {
            reply = "Invalid task information.";
            return;
        }
        pri = static_cast<PRIORITY>(priorityIt - PRIORITY_NAMES);
    }

    TYPE typ;
    if (result[5] == "*") typ = TYPE::LIFE;
    else {
        auto typeIt = find(TYPE_NAMES, end(TYPE_NAMES), result[5]);
        if (typeIt == end(TYPE_NAMES)) {
            reply = "Invalid task information.";
            return;
        }
        typ = static_cast<TYPE>(typeIt - TYPE_NAMES);
    }

    if (ss1 && ymd1.ok() /*&& Some checks*/) {
        bool success = false;
        int id = -1;
        if (result[6] == "*") {
            tie(success, id) = add(username, result[0], EventTime{ ymd1, stoi(result[2]), stoi(result[3]) }, pri, typ, nullopt);
        } else {
            year_month_day ymd2;
            stringstream ss2(result[6]);
            from_stream(ss2, "%Yy/%m/%d", ymd2);
            EventTime remindTime{ ymd2, stoi(result[7]), stoi(result[8]) };

            tie(success, id) = add(username, result[0], EventTime{ ymd1, stoi(result[2]), stoi(result[3]) },
                pri, typ, remindTime);
            if (success) {
                if (remindTime <= EventTime::now()) {
                    reply += "WARNING: Desired remind time has passed.\n";
                } else {
                    reply += "Reminder has been set.\n";
                    timer_manager[id] = make_unique<ReminderTask>(id, result[0], remindTime);
                }
            }

        }
        if (success) reply += "Successfully added 1 event.";
        else reply += "Addition failed.";
    }
}

/**timeout device*/
string getLineWithTimeout(int timeoutSeconds) {
    static atomic<bool> inputReceived{false};
    static string lineBuffer;
    thread inputThread([]() {
        string line;
        if (getline(cin, line)) {
            lineBuffer = line;
            inputReceived = true;
        }
    });
    inputThread.detach();

    auto start = chrono::steady_clock::now();
    while (chrono::steady_clock::now() - start < chrono::seconds(timeoutSeconds)) {
        if (inputReceived.load()) {
            string result = lineBuffer;
            inputReceived.store(false); 
            return result;
        }
        this_thread::sleep_for(chrono::milliseconds(50));
    }
    return "";
}

/** Enter infinite loop till quit */
string buildCommand(const vector<string>& args) {
    if (args.empty()) return "";
    string action = args[0];
    if (action == "addtask") {
        string name = "*", startDate = "*", startTime = "*", pri = "*", typ = "*", rDate = "*", rTime = "*";

        if (args.size() < 4) return "";
        name = args[1];
        startDate = args[2];
        startTime = args[3];

        if (args.size() == 5) {
            if (find(begin(PRIORITY_NAMES), end(PRIORITY_NAMES), args[4]) != end(PRIORITY_NAMES))
                pri = args[4];
            else if (find(begin(TYPE_NAMES), end(TYPE_NAMES), args[4]) != end(TYPE_NAMES))
                typ = args[4];
            else return "";
        } else if (args.size() == 6) {
            if (find(begin(PRIORITY_NAMES), end(PRIORITY_NAMES), args[4]) != end(PRIORITY_NAMES)) {
                if (find(begin(TYPE_NAMES), end(TYPE_NAMES), args[5]) == end(TYPE_NAMES)) return "";
                pri = args[4];
                typ = args[5];
            } else if (find(begin(PRIORITY_NAMES), end(PRIORITY_NAMES), args[5]) != end(PRIORITY_NAMES)) {
                if (find(begin(TYPE_NAMES), end(TYPE_NAMES), args[4]) == end(TYPE_NAMES)) return "";
                pri = args[5];
                typ = args[4];
            } else {
                rDate = args[4];
                rTime = args[5];
            }
        } else if (args.size() == 7) {
            if (find(begin(PRIORITY_NAMES), end(PRIORITY_NAMES), args[4]) != end(PRIORITY_NAMES)) {
                pri = args[4];
                rDate = args[5];
                rTime = args[6];
            } else if (find(begin(TYPE_NAMES), end(TYPE_NAMES), args[4]) != end(TYPE_NAMES)) {
                typ = args[4];
                rDate = args[5];
                rTime = args[6];
            } else return "";
        } else if (args.size() == 8) {
            if (find(begin(PRIORITY_NAMES), end(PRIORITY_NAMES), args[4]) == end(PRIORITY_NAMES)
                || find(begin(TYPE_NAMES), end(TYPE_NAMES), args[5]) == end(TYPE_NAMES))
                return "";
            pri = args[4];
            typ = args[5];
            rDate = args[6];
            rTime = args[7];
        } else if (args.size() > 8) {
            return "";
        }

        if (!isValidDateTime(startDate, startTime)
            || (rDate != "*" && !isValidDateTime(rDate, rTime))) {
            return "";
        }
        return "ADDTASK:" + name + " " + startDate + " " + startTime + " " + pri + " " + typ + " " + rDate + " " + rTime;
    }
    else if (action == "deltask") {
        if (args.size() < 2) return "";
        string idlist;
        for (size_t i = 1; i < args.size(); ++i) {
            string id = args[i];
            int parsedId;
            auto [endPtr, error] = from_chars(id.data(), id.data() + id.size(), parsedId);
            if (error != errc{} || endPtr != id.data() + id.size() || parsedId < 0)
                return "";
            if (i > 1) idlist += ",";
            idlist += id;
        }
        return "DELTASK:" + idlist;
    }
    else if (action == "showtask") {
        if (args.size() == 1) return "SHOWALL";
        else if (args.size() == 2) {
            if (args[1] == "today") return "SHOWTODAY";
            else return "SHOWTASK:" + args[1];
        }
        return "";
    }
    else if (action == "user") {
        return "USER";
    }
    else if (action == "quit") {
        return "QUIT";
    }
    return "";
}

void start_server(string username) {

    optional<SOCKET> result = socketSetup();
    if (result == nullopt) return;
    SOCKET server_fd = result.value();

    LOG() << "[SERVER] Start running.\n";
    char buffer[1024] = { 0 };

    // Job executing
    map<int, unique_ptr<ReminderTask>> timer_manager;
    load(username, timer_manager);
    cout << "Calender runs in backend. Use command to interact. (See '-h' for help)\n";

    #ifdef _WIN32
    ShowWindow(GetConsoleWindow(), SW_HIDE);
    #else
    linux_daemon();
    #endif

    using namespace chrono_literals;

    while (true) {
        sockaddr_in client_addr{};
        socklen_t addr_len = sizeof(client_addr);
        SOCKET client_fd = accept(server_fd, (sockaddr*)&client_addr, &addr_len);
        if (client_fd == INVALID_SOCKET) {
            continue;
        }

        if (client_fd != INVALID_SOCKET) {
            // Read from client
            memset(buffer, 0, 1024);
            int valread = recv(client_fd, buffer, 1024, 0);
            string reply;
            if (valread > 0) {
                string msg(buffer);
                //"ADDTASK:work 100y/1/1 1 10 * Life 100y/1/1 1 09"
                if (msg.rfind("ADDTASK:", 0) == 0) {
                    addTask(username, msg, timer_manager, reply);
                } else if (msg.rfind("SHOWTASK:", 0) == 0) {
                    LOG() << "[SERVER] Showing task.\n";
                    string date = msg.substr(9);
                    stringstream ss(date);
                    year_month_day ymd;
                    from_stream(ss, "%Yy/%m/%d", ymd);
                    if (ss && ymd.ok()) {
                        vector<Event> events = getDay(ymd);
                        if (events.size() == 0) reply = "No task in this day.";
                        for (const auto& e : events) {
                            reply += e.beautifulPrint();
                        }
                        LOG() << "[SERVER] Task fetched successfully.\n";
                    } else {
                        reply = "Task fetch failed.";
                        LOG() << "[SERVER] Task fetch failed.\n";
		    }
                } else if (msg.rfind("DELTASK:", 0) == 0) {
                    LOG() << "[SERVER] Deleting task.\n";
                    string idsPart = msg.substr(8);
                    stringstream ss(idsPart);
                    string idstr;
                    vector<int> ids;
                    bool validIds = !idsPart.empty()
                        && idsPart.front() != ',' && idsPart.back() != ',';

                    while (validIds && getline(ss, idstr, ',')) {
                        int id;
                        auto [endPtr, error] = from_chars(
                            idstr.data(), idstr.data() + idstr.size(), id);
                        if (idstr.empty() || error != errc{}
                            || endPtr != idstr.data() + idstr.size() || id < 0) {
                            validIds = false;
                            break;
                        }
                        ids.push_back(id);
                    }

                    if (!validIds || ids.empty()) {
                        reply = "Invalid task ID.";
                    } else {
                        int successCount = 0;
                        int failCount = 0;
                        string detail;
                        for (int id : ids) {
                            if (del(username, id)) {
                                successCount++;
                                auto it = timer_manager.find(id);
                                if (it != timer_manager.end()) {
                                    detail += "Reminder has been cancelled.\n";
                                    it->second->cancel();
                                    timer_manager.erase(it);
                                }
                                detail += "Task " + to_string(id) + " deleted.\n";
                            } else {
                                failCount++;
                                detail += "Task " + to_string(id)
                                    + " deletion failed (not found or permission).\n";
                            }
                        }
                        reply = "Deleted " + to_string(successCount)
                            + " task(s), failed " + to_string(failCount)
                            + ".\n" + detail;
                    }
                } else if (msg.rfind("SHOWTODAY", 0) == 0) {
                    LOG() << "[SERVER] Showing today's events.\n";
                    vector<Event> today = getToday();
                    if (today.size() == 0) reply = "No event today.";
                    for (const auto& e : today) {
                        reply += e.beautifulPrint();
                    }
                } else if (msg.rfind("SHOWALL", 0) == 0) {
                    LOG() << "[SERVER] Showing all events.\n";
                    vector<Event> events = getAll();
                    if (events.size() == 0) reply = "No event added.";
                    for (const auto& e : events) {
                        reply += e.beautifulPrint();
                    }
                } else if (msg.rfind("QUIT", 0) == 0) {
                    LOG() << "[SERVER] Quit calender.\n";
                    reply = "Calender server quit.";
                    save(username);
                    send(client_fd, reply.c_str(), reply.size(), 0);
                    closesocket(client_fd);
                    break;
                } else if (msg.rfind("USER", 0) == 0) {
                    LOG() << "[SERVER] Show current account.\n";
                    reply = "Current user is [" + username + "]";
                } else {
                    LOG() << "[SERVER] Invalid message.\n";
                    reply = "Invalid arguments.";
                }
                send(client_fd, reply.c_str(), reply.size(), 0);
            }
            closesocket(client_fd);
        }
    }
    closesocket(server_fd);
}

bool send_command(const string& cmd) {
    init_network();
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        cerr << "Socket creation failed.\n";
        return false;
    }

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

    if (connect(sock, (sockaddr*)&serv_addr, sizeof(serv_addr)) == SOCKET_ERROR) {
        cerr << "Cannot connect to backend server. Please use 'run' to start.\n";
        closesocket(sock);
        return false;
    }

    if (send(sock, cmd.c_str(), cmd.size(), 0) == SOCKET_ERROR) {
        cerr << "Failed to send command to backend server.\n";
        closesocket(sock);
        return false;
    }

    // Receive from server
    char buffer[8192] = { 0 };
    const int received = recv(sock, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) {
        cerr << "Failed to receive response from backend server.\n";
        closesocket(sock);
        return false;
    }
    cout << buffer << '\n';

    closesocket(sock);
    return true;
}

void helpPage(string pname) {
    cout << "Usage: " << pname << " [-v | --version] [-h | --help] <command> [<args>]\n\n"
        << "These are common Calender commands used in various situations:\n"
        << "start and login\n"
        << "   run        Start calender and enter login page\n"
        << "   user       See current logined account\n\n"
        << "manage tasks\n"
        << "   addtask    Add task to calender of current user\n"
        << "   showtask   Show tasks of certain criteria\n"
        << "   deltask    Delete task of certain task id\n\n"
        << "quit\n"
        << "   quit       Quit calender server\n\n"
        << "See '" << pname << " help <command>' to read about a specific subcommand.\n";
}
void commandHelp(string pname, string command) {
    if (command == "run") cout << "Usage: " << pname << " run [<username> <password>]\n";
    else if (command == "addtask")
        cout << "Usage: " << pname << " addtask <name> <startDate> <startTime>\n"
        << "    [<priority>] [<type>] [<remindDate> <remindTime>]\n"
        << "<date>:     ----y/-/-, <time>: -:-\n"
        << "<priority>: High Mid Low\n"
        << "<type>:     Study Entertainment Life\n"
        << "eg.: " << pname << " addtask birthday 2026y/7/12 7:12 HIGH LIFE 2026y/7/12 0:0\n";
    else if (command == "showtask") cout << "Usage: " << pname << " showtask [today | <date>]\n"
        << "<date>:     ----y/-/-\n"
        << "Showing all task if argument is omitted.\n";
    else if (command == "deltask") cout << "Usage: " << pname << " deltask <id> [<id1> <id2> ...]\n";
    else if (command == "quit") cout << "Usage:" << pname << " quit\n";
    else if (command == "user") cout << "Usage:" << pname << " user\n";
    else helpPage(pname);
}

int main(int argc, char* argv[]) {
    EXE_DIR = fs::absolute(fs::path(argv[0]).parent_path()).string();
    logger.setFilename(EXE_DIR + "/calendar_backend.log");
     if (argc == 1) {
        init_network();
        SOCKET testSock = socket(AF_INET, SOCK_STREAM, 0);
        if (testSock == INVALID_SOCKET) {
            cerr << "Socket creation failed.\n";
            return 1;
        }
        sockaddr_in serv_addr{};
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(PORT);
        inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

        bool serverRunning = (connect(testSock, (sockaddr*)&serv_addr, sizeof(serv_addr)) != SOCKET_ERROR);
        closesocket(testSock);
#ifdef _WIN32
        WSACleanup(); 
#endif

        if (!serverRunning) {
            cerr << "Backend server is not running. Please start it first with:\n"
                 << "  " << argv[0] << " run [username] [password]\n";
            return 1;
        }
	cout << "Command mode (timeout: 60 seconds). Type 'exit' to quit Command mode.\n";
        const int TIMEOUT_SECONDS = 60;

        while (true) {
            cout << "> " << flush;
            string input = getLineWithTimeout(TIMEOUT_SECONDS);

            if (input.empty()) {
                cout << "\nNo input for " << TIMEOUT_SECONDS << " seconds. Exiting.\n";
                break;
            }
            size_t start = input.find_first_not_of(" \t");
            if (start == string::npos) continue;
            size_t end = input.find_last_not_of(" \t");
            input = input.substr(start, end - start + 1);
            if (input == "exit") {
                cout << "Exiting Command mode.\n";
                break;
            }
            vector<string> args;
            stringstream ss(input);
            string token;
            while (ss >> token) args.push_back(token);
            if (args.empty()) continue;

            string cmd = buildCommand(args);
            if (cmd.empty()) {
                cerr << "Invalid command. See help.\n";
                continue;
            }
            send_command(cmd);
        }
        return 0;
    }
     string action = argv[1];
    string cmd = "";

    if (action == "run") {
        string username;
        if (argc == 2) {
            username = loginPage();
        } else if (argc == 4) {
            username = loginPage(argv[2], argv[3]);
        } else {
            cerr << "Wrong usage. See '-h' for help.\n";
            return 1;
        }
        start_server(username);
        return 0;
    }
    else if (action == "addtask") {
        vector<string> args;
        for (int i = 1; i < argc; ++i) args.push_back(argv[i]);
        cmd = buildCommand(args);
        if (cmd.empty()) {
            cerr << "Invalid task information.\n";
            return 1;
        }
    }
    else if (action == "deltask") {
        vector<string> args;
        for (int i = 1; i < argc; ++i) args.push_back(argv[i]);
        cmd = buildCommand(args);
        if (cmd.empty()) {
            cerr << "Invalid task ID.\n";
            return 1;
        }
    }
    else if (action == "showtask") {
        if (argc <= 2) cmd = "SHOWALL";
        else if (argc == 3) {
            string date = argv[2];
            if (date == "today") cmd = "SHOWTODAY";
            else cmd = "SHOWTASK:" + date;
        } else {
            cerr << "Invalid arguments.\n";
            return 1;
        }
    }
    else if (action == "--help" || action == "help" || action == "-h") {
        if (argc == 3) commandHelp(argv[0], argv[2]);
        else helpPage(argv[0]);
        return 0;
    }
    else if (action == "-v" || action == "--version") {
        cout << "Calender v1.0\n";
        return 0;
    }
    else if (action == "quit") {
        cmd = "QUIT";
    }
    else if (action == "user") {
        cmd = "USER";
    }
    else {
        cerr << "Unsupported arguments.\n";
        return 1;
    }

    if (cmd == "") {
        cerr << "Invalid arguments.\n";
        return 1;
    }
    return send_command(cmd) ? 0 : 1;
}
