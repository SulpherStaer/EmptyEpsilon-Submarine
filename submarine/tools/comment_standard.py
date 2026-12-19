#!/usr/bin/env python3
"""Claude Code PostToolUse hook: checks the comments an edit adds against documentation_standard.md.

Exit 2 shows findings to Claude. Clean new comments get a one-line reminder of the rules only a reader can judge.
A rule here quotes a chapter title of the standard, so change both together.
Self-check: python3 comment_standard.py --test
Count the comments of whole files that would fail: python3 comment_standard.py --count FILE...
"""
import collections
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
STANDARD = os.path.join(ROOT, "submarine", "documentation_standard.md")

# Strings are matched too, so that a comment marker inside one is skipped. Only the group "comment" counts.
CPP = (r'''R"(?P<tag>\w*)\(.*?\)(?P=tag)"|"(?:\\.|[^"\\\n])*"|'(?:\\[^'\n]+|[^'\\\n])\''''
       r'''|(?P<comment>//[^\n]*|/\*.*?\*/)''')
LUA = (r'''(?P<comment>--\[(?P<level>=*)\[.*?\](?P=level)\]|--[^\n]*)|\[(?P<depth>=*)\[.*?\](?P=depth)\]'''
       r'''|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*\'''')
# shortcut: a lone quote in a shell heredoc hides comments up to the next quote; parse heredocs if that happens.
HASH = r'''"""(?:\\.|[^\\])*?"""|\'\'\'(?:\\.|[^\\])*?\'\'\'|\\.|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|(?P<comment>(?<!\S)#[^\n]*)'''
SHELL = r'''\\.|"(?:\\.|[^"\\])*"|'[^']*'|(?P<comment>(?<!\S)#[^\n]*)'''
CMAKE = r'''\\.|"(?:\\.|[^"\\])*"|(?P<comment>#\[(?P<level>=*)\[.*?\](?P=level)\]|#[^\n]*)'''
SYNTAX = {".lua": LUA, ".cpp": CPP, ".h": CPP, ".hpp": CPP, ".sh": SHELL, ".py": HASH, ".cmake": CMAKE}

RULES = [
    ("person", re.compile(r"\b(Carlo|Sil)\b"),
     'names a person. Give the reason only; who decided goes in DESIGN.md ("Code comments")'),
    ("date", re.compile(r"\b20\d\d-\d\d-\d\d\b"),
     'has a date. Git and DESIGN.md hold those ("Code comments")'),
    ("history", re.compile(r"\b(used to be|formerly|renamed from|the old (code|version|implementation))\b", re.I),
     'tells history. Describe how it is now ("Current state")'),
    ("line number", re.compile(r"\.(cpp|hpp|h|lua|py|sh):\d+"),
     'points at a line number. Name the function or constant ("Rot resistance")'),
    ("dash or etc.", re.compile("\N{EM DASH}|(?<!/)\\betc\\b(?!/)", re.I),
     'has an em dash or "etc.". Split the sentence, or name the things ("All texts")'),
]
# Credits, and examples in the /// script reference.
EXEMPT = re.compile(r"^\W*(@?author\b|copyright\b|SPDX-|example:)", re.I)
REMINDER = ("Comments added. Check them against " + STANDARD + ': only what the code cannot show ("Code comments"), '
            'no history ("Current state"), no value that is set elsewhere without its source ("Rot resistance").')


def comments(text, path):
    """(line number, text) for each line of each comment."""
    syntax = CMAKE if os.path.basename(path) == "CMakeLists.txt" else SYNTAX.get(os.path.splitext(path)[1])
    found = []
    for match in re.finditer(syntax, text, re.S) if syntax else ():
        if match["comment"] and not match["comment"].startswith("#!"):
            first = text.count("\n", 0, match.start()) + 1
            found += [(first + offset, line.strip()) for offset, line in enumerate(match["comment"].split("\n"))]
    return found


def text_before(after, event):
    """The file as it was: the edit taken back, from the patch Claude Code sends or else from the tool input."""
    tool_input, response = event["tool_input"], event.get("tool_response")
    response = response if isinstance(response, dict) else {}
    patch = response.get("structuredPatch") or []
    if patch or response.get("type") == "update":
        lines = after.split("\n")
        for hunk in reversed(patch):
            start = max(hunk["newStart"] - 1, 0)
            lines[start:start + hunk["newLines"]] = [line[1:] for line in hunk["lines"] if line[:1] in (" ", "-")]
        return "\n".join(lines)
    if "content" in tool_input:
        return ""
    for edit in reversed(tool_input.get("edits") or [tool_input]):
        if edit.get("new_string"):
            after = after.replace(edit["new_string"], edit.get("old_string", ""), -1 if edit.get("replace_all") else 1)
    return after


def added_comments(event):
    path = event["tool_input"]["file_path"]
    with open(path, encoding="utf-8", errors="replace") as file:
        after = file.read()
    old = {comment for _, comment in comments(text_before(after, event), path)}
    return [(number, comment) for number, comment in comments(after, path) if comment not in old]


def broken_rules(comment):
    return [] if EXEMPT.search(comment) else [rule for rule in RULES if rule[1].search(comment)]


def main():
    try:
        event = json.load(sys.stdin)
        path = os.path.abspath(event["tool_input"]["file_path"])
        added = added_comments(event) if path.startswith(ROOT + os.sep) else []
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        return 0    # an unreadable event must never block an edit
    problems = [f"- line {number} {rule[2]}: {comment}" for number, comment in added for rule in broken_rules(comment)]
    if problems:
        print(f"New comments in {path} against {STANDARD}:\n" + "\n".join(problems), file=sys.stderr)
        return 2
    if any(re.search(r"\w", comment) for _, comment in added):
        print(json.dumps({"hookSpecificOutput": {"hookEventName": "PostToolUse", "additionalContext": REMINDER}}))
    return 0


def count(paths):
    totals = collections.Counter()
    for path in paths:
        with open(path, encoding="utf-8", errors="replace") as file:
            found = [(number, comment, rule[0]) for number, comment in comments(file.read(), path)
                     for rule in broken_rules(comment)]
        for number, comment, rule in found:
            totals[rule] += 1
            print(f"{path}:{number}: {rule}: {comment}")
    print(dict(totals))


def test():
    def texts(path, text):
        return [comment for _, comment in comments(text, path)]

    def names(comment):
        return [rule[0] for rule in broken_rules(comment)]

    assert texts("a.lua", 'x = "-- no" -- sub\'s\n--[[ one\ntwo ]] y = [[ -- no ]]') == ["-- sub's", "--[[ one", "two ]]"]
    assert texts("a.cpp", "u = \"http://x\"; c = '\"'; // it's\n/* one\n two */ d = R\"(// no)\";") == [
        "// it's", "/* one", "two */"]
    assert texts("a.sh", "#!/bin/sh\necho $# ${x#y} '# no' \"# no\" # yes") == ["# yes"]
    assert texts("a.py", "'''\n# no\n'''\nx = '#'  # yes") == ["# yes"]
    assert texts("CMakeLists.txt", 'set(A "#no") # it\'s') == ["# it's"]
    assert texts("a.md", "# Title") == []

    assert names("// Half damage (Sil, 2026-12-18)") == ["person", "date"]
    assert names("-- This used to be 70") == ["history"]
    assert names("// see ai.cpp:12") == ["line number"]
    assert names("// fish, sharks, etc.") == names("// fast \N{EM DASH} too fast") == ["dash or etc."]
    for fine in ("-- TODO: rebuild the rock fields once the map is designed", "// shortcut: O(n), index it when slow",
                 "/// Example: log(\"2026-12-18\")", "-- Author: Carlo", "-- no longer hears it; what was added last",
                 "// Texture used to draw the ring. The silhouette is 2.5 km wide", "//", "// tag EE-2024.12.08", "# reads /etc/hosts"):
        assert names(fine) == [], fine

    after = "-- by Sil\nnew = 1 -- by Carlo\n"
    edit = {"tool_input": {"old_string": "old = 1", "new_string": "new = 1 -- by Carlo"}}
    patch = [{"newStart": 1, "newLines": 2, "lines": [" -- by Sil", "-old = 1", "+new = 1 -- by Carlo"]}]
    write = {"tool_input": {"content": after}, "tool_response": {"structuredPatch": patch}}
    edits = {"tool_input": {"edits": [edit["tool_input"]]}}
    assert {text_before(after, event) for event in (edit, write, edits)} == {"-- by Sil\nold = 1\n"}
    assert text_before(after, {"tool_input": {"content": after}}) == ""
    same = {"tool_input": {"content": after}, "tool_response": {"type": "update", "structuredPatch": []}}
    assert text_before(after, same) == after
    print("ok")


if __name__ == "__main__":
    if sys.argv[1:2] == ["--test"]:
        test()
    elif sys.argv[1:2] == ["--count"]:
        count(sys.argv[2:])
    else:
        sys.exit(main())
