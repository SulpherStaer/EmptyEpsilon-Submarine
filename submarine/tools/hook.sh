#!/usr/bin/env bash
# Claude Code PostToolUse hook: runs tools/check.sh on the edited file; exit 2 shows the findings to Claude.
FILE="$(python3 -c 'import json,sys; print(json.load(sys.stdin).get("tool_input",{}).get("file_path",""))')"
[ -z "$FILE" ] && exit 0
OUT="$("$(dirname "$0")/check.sh" "$FILE" 2>&1)" || { echo "$OUT" >&2; exit 2; }
exit 0
