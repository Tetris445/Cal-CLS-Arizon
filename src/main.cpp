#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <map>
#include <set>
#include <iomanip>
#include <cctype>
#include <variant>
#include <functional>

std::set<std::string> loadedLibs;
std::map<std::string, double> libConstants;
std::map<std::string, double> variables;
std::map<std::string, std::string> customTags;

void loadLibrary(const std::string& name, bool isCore) {
    if (loadedLibs.find(name) != loadedLibs.end()) return;
    loadedLibs.insert(name);
    if (name == "color") { libConstants["RED_VAL"] = 255; libConstants["GREEN_VAL"] = 128; }
    else if (name == "math_adv") { libConstants["PI"] = M_PI; libConstants["E"] = M_E; }
}

using Value = std::variant<double, std::string>;

std::string value_to_string(const Value& v) {
    if (std::holds_alternative<double>(v)) {
        double d = std::get<double>(v);
        if (d == floor(d) && std::abs(d) < 1e15) {
            std::ostringstream oss; oss << (long long)d; return oss.str();
        }
        std::ostringstream oss; oss << std::setprecision(6) << d; return oss.str();
    }
    return std::get<std::string>(v);
}

size_t findClosingParen(const std::string& s, size_t start) {
    int depth = 1; bool inStr = false;
    for (size_t i = start + 1; i < s.size(); ++i) {
        if (s[i] == '"') inStr = !inStr;
        if (!inStr) { if (s[i] == '(') depth++; else if (s[i] == ')') depth--; if (depth == 0) return i; }
    } return std::string::npos;
}

size_t findClosingBrace(const std::string& s, size_t start) {
    int depth = 1; bool inStr = false;
    for (size_t i = start + 1; i < s.size(); ++i) {
        if (s[i] == '"') inStr = !inStr;
        if (!inStr) { if (s[i] == '{') depth++; else if (s[i] == '}') depth--; if (depth == 0) return i; }
    } return std::string::npos;
}

std::string clean(const std::string& s) {
    std::string res = ""; bool inStr = false;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '"') inStr = !inStr;
        if (inStr || c == '\n') { res += c; continue; }
        if (isspace(c)) {
            bool prevId = (i > 0 && (isalnum(s[i-1]) || s[i-1] == '_' || s[i-1] == '$'));
            bool nextId = (i + 1 < s.size() && (isalnum(s[i+1]) || s[i+1] == '_' || s[i+1] == '$'));
            if (prevId && nextId) res += ' '; continue;
        }
        res += c;
    }
    return res;
}

// === УМНЫЙ ПАРСЕР АРГУМЕНТОВ ===
std::vector<std::string> smartSplitArgs(const std::string& args) {
    std::vector<std::string> result;
    std::string current = "";
    int depth = 0; bool inStr = false;
    for (char c : args) {
        if (c == '"') inStr = !inStr;
        if (!inStr) {
            if (c == '(' || c == '{') depth++;
            if (c == ')' || c == '}') depth--;
            if (c == ',' && depth == 0) { result.push_back(current); current = ""; continue; }
        }
        current += c;
    }
    if (!current.empty()) result.push_back(current);
    return result;
}

// === РАЗВОРАЧИВАНИЕ ТЕГОВ ===
std::string expandCustomTags(std::string content) {
    int maxDepth = 10, depth = 0; bool changed = true;
    while (changed && depth < maxDepth) {
        changed = false; depth++;
        for (const auto& [tagName, body] : customTags) {
            std::string openTag = "<<" + tagName + ">>";
            std::string closeTag = "<</" + tagName + ">>";
            size_t pos = 0;
            while ((pos = content.find(openTag, pos)) != std::string::npos) {
                size_t endPos = content.find(closeTag, pos);
                if (endPos == std::string::npos) break;
                std::string args = content.substr(pos + openTag.length(), endPos - pos - openTag.length());
                std::vector<std::string> argList = smartSplitArgs(args);
                std::string expanded = body;
                for (size_t i = 0; i < argList.size(); ++i) {
                    std::string placeholder = "$" + std::to_string(i + 1);
                    size_t pPos = 0;
                    while ((pPos = expanded.find(placeholder, pPos)) != std::string::npos) {
                        expanded.replace(pPos, placeholder.length(), argList[i]);
                        pPos += argList[i].length();
                    }
                }
                content.replace(pos, endPos + closeTag.length() - pos, expanded);
                pos += expanded.length(); changed = true;
            }
        }
    }
    return content;
}

Value arizon_eval(std::string expr) {
    std::string s = clean(expr);
    if (s.empty()) return 0.0;
    try {
        if (s.front() == '"' && s.back() == '"') {
            std::string str = s.substr(1, s.size() - 2), res = "";
            for(size_t i=0; i<str.size(); ++i) {
                if(str[i]=='\\' && i+1<str.size() && str[i+1]=='n') { res+='\n'; i++; } else res+=str[i];
            }
            return res;
        }
        if (!s.empty() && s[0] == '$') {
            size_t eqPos = s.find('=');
            if (eqPos != std::string::npos) {
                std::string varName = s.substr(1, eqPos - 1);
                Value val = arizon_eval(s.substr(eqPos + 1));
                if (std::holds_alternative<double>(val)) variables[varName] = std::get<double>(val);
                return val;
            }
        }
        std::string resolved = ""; size_t i = 0;
        while (i < s.size()) {
            if (s[i] == '$' && i + 1 < s.size() && (isalpha(s[i+1]) || s[i+1] == '_')) {
                std::string varName = ""; size_t j = i + 1;
                while (j < s.size() && (isalnum(s[j]) || s[j] == '_')) { varName += s[j]; j++; }
                if (variables.count(varName)) {
                    std::ostringstream oss; double d = variables[varName];
                    if (d == floor(d) && std::abs(d) < 1e15) oss << (long long)d; else oss << std::setprecision(10) << d;
                    resolved += oss.str();
                } else resolved += "$" + varName;
                i = j;
            } else { resolved += s[i]; i++; }
        }
        s = resolved;
        if (s.rfind("if(", 0) == 0) {
            size_t condEnd = findClosingParen(s, 2);
            if (condEnd != std::string::npos) {
                std::string condition = s.substr(3, condEnd - 3);
                size_t trueStart = s.find('{', condEnd + 1);
                if (trueStart != std::string::npos) {
                    size_t trueEnd = findClosingBrace(s, trueStart);
                    std::string trueBlock = s.substr(trueStart + 1, trueEnd - trueStart - 1);
                    std::string falseBlock = "";
                    size_t elsePos = s.find("else", trueEnd + 1);
                    if (elsePos != std::string::npos) {
                        size_t falseStart = s.find('{', elsePos);
                        if (falseStart != std::string::npos) {
                            size_t falseEnd = findClosingBrace(s, falseStart);
                            falseBlock = s.substr(falseStart + 1, falseEnd - falseStart - 1);
                        }
                    }
                    Value condVal = arizon_eval(condition);
                    double condNum = std::holds_alternative<double>(condVal) ? std::get<double>(condVal) : 0;
                    if (condNum != 0) return arizon_eval(trueBlock);
                    else if (!falseBlock.empty()) return arizon_eval(falseBlock);
                    return 0.0;
                }
            }
        }
        std::vector<std::pair<std::string, std::function<bool(double,double)>>> ops = {
            {">=", [](double a, double b){ return a >= b; }}, {"<=", [](double a, double b){ return a <= b; }},
            {"==", [](double a, double b){ return std::abs(a-b) < 1e-9; }}, {"!=", [](double a, double b){ return std::abs(a-b) >= 1e-9; }},
            {">", [](double a, double b){ return a > b; }}, {"<", [](double a, double b){ return a < b; }}
        };
        for (const auto& op : ops) {
            size_t pos = s.find(op.first);
            if (pos != std::string::npos) {
                double left = std::get<double>(arizon_eval(s.substr(0, pos)));
                double right = std::get<double>(arizon_eval(s.substr(pos + op.first.length())));
                return op.second(left, right) ? 1.0 : 0.0;
            }
        }
        if (libConstants.count(s)) return libConstants[s];
        if (s == "PI") return M_PI; if (s == "E") return M_E;
        bool isNumber = true;
        for (char c : s) if (!isdigit(c) && c != '.' && c != '-') { isNumber = false; break; }
        if (isNumber) return std::stod(s);
        if (s.front() == '(' && s.back() == ')') {
            size_t close = findClosingParen(s, 0);
            if (close == s.size() - 1) return arizon_eval(s.substr(1, s.size() - 2));
        }
        size_t parenPos = s.find('(');
        if (parenPos != std::string::npos && parenPos > 0) {
            std::string funcName = s.substr(0, parenPos);
            if (funcName == "sin" || funcName == "cos" || funcName == "tan" || funcName == "log" || funcName == "ln" || funcName == "sqrt" || funcName == "abs") {
                size_t closePos = findClosingParen(s, parenPos);
                if (closePos != std::string::npos) {
                    double val = std::get<double>(arizon_eval(s.substr(parenPos + 1, closePos - parenPos - 1)));
                    if (funcName == "sin") return sin(val); if (funcName == "cos") return cos(val);
                    if (funcName == "tan") return tan(val); if (funcName == "log") return log10(val);
                    if (funcName == "ln") return log(val); if (funcName == "sqrt") return sqrt(val);
                    if (funcName == "abs") return abs(val);
                }
            }
        }
        int depth = 0;
        for (int i = s.size() - 1; i >= 0; --i) {
            if (s[i] == ')') depth++; if (s[i] == '(') depth--;
            if (depth == 0 && (s[i] == '+' || s[i] == '-') && i > 0) {
                if (i==0 || s[i-1]=='(' || s[i-1]=='+' || s[i-1]=='-' || s[i-1]=='*' || s[i-1]=='/' || s[i-1]=='^') continue;
                Value leftV = arizon_eval(s.substr(0, i)); Value rightV = arizon_eval(s.substr(i + 1));
                if (std::holds_alternative<std::string>(leftV) || std::holds_alternative<std::string>(rightV)) return value_to_string(leftV) + value_to_string(rightV);
                double left = std::get<double>(leftV); double right = std::get<double>(rightV);
                return (s[i] == '+') ? left + right : left - right;
            }
        }
        depth = 0;
        for (int i = s.size() - 1; i >= 0; --i) {
            if (s[i] == ')') depth++; if (s[i] == '(') depth--;
            if (depth == 0 && (s[i] == '*' || s[i] == '/')) {
                double left = std::get<double>(arizon_eval(s.substr(0, i)));
                double right = std::get<double>(arizon_eval(s.substr(i + 1)));
                if (s[i] == '*') return left * right;
                if (s[i] == '/') return (right != 0 ? left / right : 0);
            }
        }
        for (int i = s.size() - 1; i >= 0; --i) {
            if (s[i] == '^') {
                double base = std::get<double>(arizon_eval(s.substr(0, i)));
                double exp = std::get<double>(arizon_eval(s.substr(i + 1)));
                return pow(base, exp);
            }
        }
        return std::stod(s);
    } catch (...) { return 0.0; }
}

const std::string RESET = "\033[0m"; const std::string BOLD = "\033[1m"; const std::string YELLOW = "\033[1;33m";
std::map<std::string, std::string> colorMap = {{"red", "\033[31m"}, {"green", "\033[32m"}, {"yellow", "\033[33m"}, {"blue", "\033[34m"}, {"magenta", "\033[35m"}, {"cyan", "\033[36m"}, {"white", "\033[37m"}};
std::string applyCLS(const std::string& clsStr) {
    std::string res = ""; size_t s = clsStr.find("<"), e = clsStr.find(">");
    if (s != std::string::npos && e != std::string::npos) {
        std::istringstream iss(clsStr.substr(s+1, e-s-1)); std::string p;
        while (iss >> p) { if (colorMap.count(p)) res += colorMap[p]; if (p == "bold") res += BOLD; }
    } return res;
}

void renderText(const std::string& content, const std::string& cls) {
    std::string style = applyCLS(cls); std::cout << "\n" << style;
    std::istringstream stream(content); std::string line; bool firstLine = true;
    while (std::getline(stream, line)) {
        if (!firstLine) std::cout << "\n";
        std::string trimmed = line; trimmed.erase(0, trimmed.find_first_not_of(" \t"));
        if (!trimmed.empty() && trimmed[0] == '$' && trimmed.find('=') != std::string::npos) {
            arizon_eval(trimmed); firstLine = false; continue;
        }
        size_t pos = 0;
        while ((pos = line.find("= ", pos)) != std::string::npos) {
            std::string formula = line.substr(pos + 2);
            formula.erase(0, formula.find_first_not_of(" \t"));
            while(!formula.empty() && formula.back()==' ') formula.pop_back();
            if (!formula.empty()) {
                Value result = arizon_eval(formula);
                std::string resStr = value_to_string(result);
                line = line.substr(0, pos + 2) + YELLOW + resStr + RESET + style;
                break;
            }
            pos += 2;
        }
        std::cout << line; firstLine = false;
    }
    std::cout << RESET << "\n";
}

void preprocessDefines(std::string& src) {
    std::string defineOpen = "#define "; std::string defineClose = "<</define>>";
    size_t pos = 0;
    while ((pos = src.find(defineOpen, pos)) != std::string::npos) {
        size_t lineEnd = src.find('\n', pos);
        std::string defLine = src.substr(pos + defineOpen.length(), lineEnd - (pos + defineOpen.length()));
        defLine.erase(0, defLine.find_first_not_of(" \t")); defLine.erase(defLine.find_last_not_of(" \t\r\n") + 1);
        size_t tStart = defLine.find("<<"); size_t tEnd = defLine.find(">>");
        if (tStart != std::string::npos && tEnd != std::string::npos) {
            std::string tagName = defLine.substr(tStart + 2, tEnd - tStart - 2);
            size_t bodyStart = lineEnd + 1; size_t bodyEnd = src.find(defineClose, bodyStart);
            if (bodyEnd != std::string::npos) {
                customTags[tagName] = src.substr(bodyStart, bodyEnd - bodyStart);
                src.erase(pos, bodyEnd + defineClose.length() - pos); pos = bodyStart;
            } else pos = lineEnd;
        } else pos = lineEnd;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) { std::cerr << "Использование: ./cal-engine <файл.cal>\n"; return 1; }
    std::ifstream file(argv[1]); if (!file.is_open()) { std::cerr << "Ошибка файла\n"; return 1; }
    std::stringstream buf; buf << file.rdbuf(); std::string src = buf.str();
    size_t pos = 0;
    while ((pos = src.find("#inbiblions", pos)) != std::string::npos) {
        size_t e = src.find("\n", pos); auto l = src.substr(pos, e-pos);
        size_t s=l.find("<"), c=l.find(">");
        if(s!=std::string::npos && c!=std::string::npos) loadLibrary(l.substr(s+1,c-s-1), true); pos = e;
    }
    pos = 0;
    while ((pos = src.find("#defedor", pos)) != std::string::npos) {
        size_t e = src.find("\n", pos); auto l = src.substr(pos, e-pos);
        size_t s=l.find("<"), c=l.find(">");
        if(s!=std::string::npos && c!=std::string::npos) loadLibrary(l.substr(s+1,c-s-1), false); pos = e;
    }
    preprocessDefines(src);
    pos = 0;
    while (pos < src.length()) {
        size_t nTx = src.find("<<text", pos);
        if (nTx == std::string::npos) break;
        size_t tE = src.find(">>", nTx); size_t cT = src.find("<</text>>", tE);
        if (tE != std::string::npos && cT != std::string::npos) {
            std::string attr = src.substr(nTx + 6, tE - nTx - 6);
            std::string cont = src.substr(tE + 2, cT - tE - 2);
            cont = expandCustomTags(cont);
            std::string cls = ""; size_t cp = attr.find("cls=\"");
            if (cp != std::string::npos) { size_t ce = attr.find("\"", cp+5); cls = attr.substr(cp+5, ce-cp-5); }
            renderText(cont, cls); pos = cT + 9;
        } else break;
    }
    return 0;
}
