#include <iostream>
#include <string>
#include <regex>

// ANSI коды для Termux
const std::string RESET = "\033[0m";
const std::string BLUE = "\033[34m";      // Синий для main.cpp
const std::string DARK_RED = "\033[31m";  // Темно-красный для error
const std::string YELLOW = "\033[33m";    // Желтый для warning
const std::string BOLD = "\033[1m";

int main() {
    std::string line;
    // Читаем вывод компилятора построчно
    while (std::getline(std::cin, line)) {
        
        // 1. Красим имя файла (main.cpp:19:55) в синий
        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string filePart = line.substr(0, colonPos);
            std::cout << BLUE << BOLD << filePart << RESET;
            line = line.substr(colonPos);
        }

        // 2. Красим слово "error" в темно-красный
        size_t errPos = line.find("error:");
        if (errPos != std::string::npos) {
            std::cout << line.substr(0, errPos);
            std::cout << DARK_RED << BOLD << "error:" << RESET;
            line = line.substr(errPos + 6);
        } 
        // 3. Красим "warning" в желтый
        else {
            size_t warnPos = line.find("warning:");
            if (warnPos != std::string::npos) {
                std::cout << line.substr(0, warnPos);
                std::cout << YELLOW << BOLD << "warning:" << RESET;
                line = line.substr(warnPos + 8);
            }
        }

        // Выводим остаток строки обычным цветом
        std::cout << line << "\n";
    }
    return 0;
}
