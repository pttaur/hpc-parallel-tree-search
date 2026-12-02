#!/usr/bin/env bash
# Вспомогательные функции для скриптов запуска. Подключается через source.

# Оставить только строку RESULT из stdout программы.
extract_result() {
    awk '/^RESULT/{print; exit}'
}

# csv_field "<RESULT ... key=value ...>" key
csv_field() {
    local line="$1"
    local key="$2"
    awk -v key="$key" '{
        for (i = 1; i <= NF; i++) {
            n = split($i, a, "=");
            if (n == 2 && a[1] == key) { print a[2]; exit }
        }
    }' <<< "$line"
}
