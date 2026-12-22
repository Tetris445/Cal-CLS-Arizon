#!/bin/bash
# Скрипт для быстрого обновления CLS артов

ART_FILE="$HOME/.nanorc_cal"

# Добавляем новые ASCII-арты в конец файла
cat >> "$ART_FILE" << 'EOF'

# === ASCII ART STYLES ===
# Рамки
color brightcyan "╔══════════════════════╗"
color brightcyan "║                      ║"  
color brightcyan "╚══════════════════════╝"

color brightmagenta "╭──────────────────────╮"
color brightmagenta "│                      │"
color brightmagenta "╰──────────────────────╯"

# Разделители
color yellow "━━━━━━━━━━━━━━━━━━━━━━"
color cyan "══════════════════════"
color green "──────────────────────"

# Иконки
color brightgreen "✓"
color brightred "✗"
color brightyellow "⚠"
color brightblue "★"
color brightwhite "→"
color brightred "♥"

# Прогресс-бары (базовые)
color brightgreen "█"
color brightblack "░"
EOF

echo "✅ CLS арты добавлены!"
