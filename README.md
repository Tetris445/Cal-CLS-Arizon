# Cal-CLS-Arizon Engine 🔥

**Fast, Safe, and Beautiful Terminal Reporting Engine.**

Arizon is a C++ based engine for generating styled terminal reports using a custom markup language (Cal) and a safe mathematical expression evaluator (Arizon). It combines the speed of compiled C++ with the flexibility of custom tags, ASCII art, and logic.

## ✨ Features
- ⚡ **Blazing Fast:** Compiled C++ binary, no dependencies, instant startup.
- 🎨 **CLS Styling:** Built-in support for ANSI colors, bold text, and adaptive ASCII art frames.
- 🧮 **Arizon Math:** Safe evaluation of expressions, variables, and logic (`if/else`).
- 🏗️ **Custom Tags:** Define your own UI components (buttons, alerts, stats) directly in `.cal` files via preprocessor.
- 🛡️ **Secure:** Sandboxed execution environment with syntax validation.

## 🚀 Quick Start

### Build from source
```bash
clang++ -std=c++17 -o cal-engine src/main.cpp
```

### Run example
```bash
./cal-engine examples/tags_test.cal
```

## 📄 Example (.cal file)

```cal
#define <<btn>>
╭──────────────╮
│  $1          │
╰──────────────╯
<</define>>

<<text cls="#color {<cyan bold}>">>
    Hello World!
    <<btn>>Click Me<</btn>>
    Result: = 10 + 5 * 2
<</text>>
```

## 🛠️ Architecture
- **Cal:** Markup language for structure and layout.
- **CLS:** Styling language for visuals (colors, themes).
- **Arizon:** Expression evaluator for math and logic.
- **Ariol:** Static analysis tool for syntax checking.

## 📜 License
MIT License. Feel free to use, modify, and distribute.
