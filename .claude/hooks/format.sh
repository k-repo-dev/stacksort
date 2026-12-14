#!/bin/sh
file=$(jq -r '.tool_input.file_path // empty')
case "$file" in
*.c | *.h | *.cpp | *.hpp | *.cc) ;;
*) exit 0 ;;
esac
[ -f "$file" ] || exit 0
command -v clang-format-18 >/dev/null 2>&1 || exit 0
clang-format-18 -i "$file"
