#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <stack>
#include <algorithm>
#include <cctype>

const std::string RED = "\033[1;31m";
const std::string YELLOW = "\033[1;33m";
const std::string RESET = "\033[0m";

// Проверка одной формулы на синтаксическую корректность
bool checkFormula(const std::string& f) {
    if (f.empty()) return false;
    
    std::stack<char> parenStack;
    std::stack<char> braceStack;
    bool inString = false;
    
    for (size_t i = 0; i < f.size(); ++i) {
        char c = f[i];
        
        // Обработка строк
        if (c == '"') {
            inString = !inString;
            continue;
        }
        
        // Если мы внутри строки, пропускаем всё
        if (inString) continue;
        
        // Скобки
        if (c == '(') parenStack.push(c);
        else if (c == ')') {
            if (parenStack.empty()) return false;
            parenStack.pop();
        }
        
        // Фигурные скобки
        else if (c == '{') braceStack.push(c);
        else if (c == '}') {
            if (braceStack.empty()) return false;
            braceStack.pop();
        }
        
        // Проверка допустимых символов
        else {
            bool valid = isalnum(c) || c == '_' || c == '$' || c == '.' ||
                         c == '+' || c == '-' || c == '*' || c == '/' || c == '^' ||
                         c == ' ' || c == '&' || c == '|' || c == '!' || 
                         c == '=' || c == '>' || c == '<';
            if (!valid) return false;
        }
    }
    
    // Проверяем, что все скобки закрыты и мы не внутри строки
    return parenStack.empty() && braceStack.empty() && !inString;
}

// Находит начало формулы, пропуская вложенные конструкции
size_t findFormulaStart(const std::string& line, size_t startPos) {
    bool inString = false;
    int parenDepth = 0;
    int braceDepth = 0;
    
    for (size_t i = startPos; i < line.size(); ++i) {
        char c = line[i];
        
        // Обработка строк
        if (c == '"') {
            inString = !inString;
            continue;
        }
        
        // Если внутри строки, пропускаем
        if (inString) continue;
        
        // Отслеживаем глубину скобок
        if (c == '(') parenDepth++;
        else if (c == ')') parenDepth--;
        else if (c == '{') braceDepth++;
        else if (c == '}') braceDepth--;
        
        // Ищем "= " только на верхнем уровне (вне скобок и фигурных скобок)
        if (parenDepth == 0 && braceDepth == 0 && i + 1 < line.size()) {
            if (line[i] == '=' && line[i+1] == ' ') {
                // Проверяем, что это не "=="
                if (i > 0 && line[i-1] == '=') continue;
                return i;
            }
            // Для таблиц: "| ="
            if (i + 2 < line.size() && line[i] == '|' && line[i+1] == ' ' && line[i+2] == '=') {
                return i;
            }
        }
    }
    
    return std::string::npos;
}

int validateArizon(const std::string& source) {
    int errors = 0;
    std::istringstream stream(source);
    std::string line;
    
    while (std::getline(stream, line)) {
        size_t pos = 0;
        
        while (pos < line.size()) {
            size_t eqPos = findFormulaStart(line, pos);
            if (eqPos == std::string::npos) break;
            
            // Определяем начало формулы
            size_t formulaStart;
            if (eqPos + 2 < line.size() && line[eqPos] == '|' && line[eqPos+1] == ' ' && line[eqPos+2] == '=') {
                formulaStart = eqPos + 3; // "| ="
            } else {
                formulaStart = eqPos + 2; // "= "
            }
            
            // Извлекаем формулу
            std::string formula = line.substr(formulaStart);
            
            // Обрезаем по следующему разделителю таблицы '|'
            size_t pipePos = formula.find('|');
            if (pipePos != std::string::npos) {
                formula = formula.substr(0, pipePos);
            }
            
            // Чистка пробелов
            formula.erase(0, formula.find_first_not_of(" \t"));
            while (!formula.empty() && formula.back() == ' ') formula.pop_back();
            
            // Проверяем
            if (!checkFormula(formula)) {
                errors++;
            }
            
            pos = eqPos + 2;
        }
    }
    return errors;
}

int main(int argc, char* argv[]) {
    if (argc < 2) return 1;
    std::ifstream file(argv[1]);
    if (!file.is_open()) return 1;
    
    std::stringstream buf; buf << file.rdbuf();
    int errorCount = validateArizon(buf.str());
    
    if (errorCount == 0) return 0;
    
    std::cerr << RED << "Error:" << YELLOW << errorCount << RESET << "\n";
    return 1;
}
