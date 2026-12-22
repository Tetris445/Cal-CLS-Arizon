#include <iostream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sqlite3.h>

// Простая функция для генерации ответа на Cal
std::string handleCalRequest(const std::string& query) {
    // Симуляция работы с БД и данными
    std::string response = "<<!DOCTYPE Cal>>\n<<page cls=\"#fill {<#000>} #font {<Courier New}>\">\n";
    
    if (query.find("status") != std::string::npos) {
        response += "  <<header cls=\"#vector {<lime glow}> #font {<Bold 24px}>\">>Система в норме<</header>>\n";
        response += "  <<text cls=\"#vector {<cyan}> #type {<net_status}>\">>Сеть: Активна | Порт: 8080<</text>>\n";
    } else {
        response += "  <<text cls=\"#vector {<white}>\">>Ожидание команды...<</text>>\n";
    }
    
    response += "<</page>>\n";
    return response;
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    
    // Создаем сокет
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed"); exit(EXIT_FAILURE);
    }
    
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);
    
    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 3);
    
    std::cout << "🚀 Cal Network Engine запущен на порту 8080\n";
    std::cout << "💡 Тест: curl http://localhost:8080/status\n";

    while (true) {
        if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("accept"); exit(EXIT_FAILURE);
        }
        
        char buffer[3072] = {0};
        read(new_socket, buffer, 3072);
        std::string request(buffer);
        
        // Обрабатываем Cal-запрос
        std::string calOutput = handleCalRequest(request);
        
        // Формируем HTTP-ответ
        std::string httpHeader = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n\r\n";
        std::string fullResponse = httpHeader + calOutput;
        
        send(new_socket, fullResponse.c_str(), fullResponse.size(), 0);
        close(new_socket);
    }
    return 0;
}
