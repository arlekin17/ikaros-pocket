#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <string>
#include <thread>
#include <atomic>

class WebServer {
public:
    WebServer(int port = 8080);
    ~WebServer();
    
    bool start();
    void stop();
    bool isRunning() const { return running; }
    
    // Получить текущее состояние приложения (вызывается из JS)
    std::string getAppState();
    
    // Обработать команду от клиента
    void handleCommand(const std::string& command);
    
private:
    int port;
    int server_fd;
    std::atomic<bool> running;
    std::thread server_thread;
    
    void serverLoop();
    std::string handleRequest(const std::string& request);
    std::string readFile(const std::string& path);
};

#endif // WEB_SERVER_H