#include "web_server.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// Внешние переменные из твоего приложения
extern void handle_web_command(const std::string& cmd);  // Обработчик команд

// Глобальная переменная для JSON состояния (определена здесь)
std::string g_current_state_json = "{}";

WebServer::WebServer(int port) : port(port), server_fd(-1), running(false) {}

WebServer::~WebServer() {
    stop();
}

bool WebServer::start() {
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "[WEB] Socket creation failed" << std::endl;
        return false;
    }
    
    // Позволяем переиспользовать порт
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);
    
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "[WEB] Bind failed on port " << port << std::endl;
        close(server_fd);
        return false;
    }
    
    if (listen(server_fd, 3) < 0) {
        std::cerr << "[WEB] Listen failed" << std::endl;
        close(server_fd);
        return false;
    }
    
    running = true;
    server_thread = std::thread(&WebServer::serverLoop, this);
    
    std::cout << "[WEB] Server started on port " << port << std::endl;
    std::cout << "[WEB] Open browser: http://<pi-ip>:" << port << std::endl;
    
    return true;
}

void WebServer::stop() {
    running = false;
    if (server_fd >= 0) {
        close(server_fd);
        server_fd = -1;
    }
    if (server_thread.joinable()) {
        server_thread.join();
    }
}

void WebServer::serverLoop() {
    while (running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            if (running) {
                std::cerr << "[WEB] Accept failed" << std::endl;
            }
            continue;
        }
        
        // Читаем запрос
        char buffer[4096] = {0};
        int bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
        
        if (bytes_read > 0) {
            std::string request(buffer);
            std::string response = handleRequest(request);
            
            // Отправляем ответ
            write(client_fd, response.c_str(), response.length());
        }
        
        close(client_fd);
    }
}

std::string WebServer::handleRequest(const std::string& request) {
    // Парсим метод и путь
    std::istringstream iss(request);
    std::string method, path, protocol;
    iss >> method >> path >> protocol;
    
    // GET запросы - отдаём файлы
    if (method == "GET") {
        if (path == "/" || path == "/index.html") {
            std::string html = readFile("web/index.html");
            return "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n" + html;
        }
        else if (path == "/style.css") {
            std::string css = readFile("web/style.css");
            return "HTTP/1.1 200 OK\r\nContent-Type: text/css\r\n\r\n" + css;
        }
        else if (path == "/script.js") {
            std::string js = readFile("web/script.js");
            return "HTTP/1.1 200 OK\r\nContent-Type: application/javascript\r\n\r\n" + js;
        }
        else if (path == "/api/state") {
            // Возвращаем текущее состояние приложения
            return "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\n\r\n" + getAppState();
        }
        else {
            return "HTTP/1.1 404 Not Found\r\n\r\n";
        }
    }
    
    // POST запросы - обрабатываем команды
    else if (method == "POST") {
        if (path == "/api/command") {
            // Извлекаем тело запроса
            size_t body_start = request.find("\r\n\r\n");
            if (body_start != std::string::npos) {
                std::string body = request.substr(body_start + 4);
                handleCommand(body);
            }
            return "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\n\r\n{\"status\":\"ok\"}";
        }
    }
    
    return "HTTP/1.1 405 Method Not Allowed\r\n\r\n";
}

std::string WebServer::readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[WEB] Cannot open file: " << path << std::endl;
        return "";
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

std::string WebServer::getAppState() {
    // Возвращаем JSON состояние приложения
    // Этот метод должен быть реализован в твоём коде
    return g_current_state_json;
}

void WebServer::handleCommand(const std::string& command) {
    // Передаём команду в обработчик приложения
    handle_web_command(command);
}