#!/usr/bin/env bash
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
# Shared config key-set comparison helper for the portable launcher and handoff.

config_assignment_keys() {
    local file=$1
    awk '
        {
            line = $0
            sub(/\r$/, "", line)
            trimmed = line
            sub(/^[ \t]+/, "", trimmed)
            if (trimmed == "" || substr(trimmed, 1, 1) == "#")
                next
            pos = index(line, "=")
            if (pos == 0)
                next
            key = substr(line, 1, pos - 1)
            sub(/^[ \t]+/, "", key)
            sub(/[ \t]+$/, "", key)
            if (length(key) >= 2) {
                first = substr(key, 1, 1)
                last = substr(key, length(key), 1)
                if ((first == "\"" && last == "\"") || (first == "\047" && last == "\047"))
                    key = substr(key, 2, length(key) - 2)
            }
            if (key != "")
                print key
        }
    ' "$file" | LC_ALL=C sort -u
}

config_key_sets_equal() {
    local left=$1 right=$2 left_keys right_keys
    [[ -f $left && -f $right ]] || return 1
    left_keys=$(config_assignment_keys "$left") || return 1
    right_keys=$(config_assignment_keys "$right") || return 1
    [[ $left_keys == "$right_keys" ]]
}
