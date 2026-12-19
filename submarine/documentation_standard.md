# Documentation standard

Rules for every text in this project: what goes in, what stays out, how it is written and how it is checked.

## 1. Purpose

1. A newcomer can work on the project with its texts alone, without asking the author.
2. Someone who does not program can follow a guide to the end.

## 2. Which rules apply where

| Text | For | Chapters |
|---|---|---|
| Code comments | whoever changes the code | "Current state", "Rot resistance", "Code comments" |
| Guides and READMEs | people who build, change or run the game | "Current state", "Rot resistance", "Guides", "Files and checking" |
| `DESIGN.md`, `NEXT.md` | whoever decides or builds next | "Current state", "Rot resistance", "Decisions and plans", "Files and checking" |
| In-game text, GM instructions | players and game masters | "In-game text and GM instructions" |

The chapter "All texts" applies to every row.

## 3. All texts

1. Write comments, guides and project documents in English.
2. Lean wins over descriptive. A long text is not read.
3. A sentence stays only if the reader needs it to do something or to recognise something.
4. A warning that gives the reader nothing to do is noise. Delete it.
5. One thing has one name, in code, guides and game alike. Repeat the name instead of varying it.
6. The main verb is the action: "check the log", not "perform a check of the log".
7. Say which way and how much, or leave it out: "doubles the range", not "affects the range".
8. Name what you refer to: "this limit means", not "this means".
9. Write no em dashes and no "etc.". Split the sentence, and name the things or stop.
10. Write no password or key. Say where it is kept.
11. If a sentence still fails after two rewrites, change the form: a table, a list or an example.

## 4. Current state

1. Describe how the project is now. The code wins over older text, so check each statement against it.
2. Leave out history, people and plans. Git holds what changed, when and by whom.
3. Where a reader would otherwise undo something deliberate, give the reason or the consequence in one sentence.
4. When the code changes, change its comments and guides in the same commit.
5. Mark what was not checked: "Not tested: \<what\>". Do not write "probably" or "should work".

Exceptions: `DESIGN.md` and `NEXT.md` hold decisions and plans (see "Decisions and plans"). A comment may hold a
`TODO` or `shortcut:` (see "Code comments").

## 5. Rot resistance

A statement rots when it becomes false while nobody edits the text.

1. Refer to a thing by its name: a function, a constant, a file, a chapter title. Never by its position in a list.
2. Give a line number only next to the release tag it belongs to, and never in a comment.
3. Do not repeat a value that is set elsewhere. Name the constant or the file that holds it.
4. If the reader needs the value itself, give it and say where it is set.
5. Give no count as an expected value. Give the check: "each station once", not "expect 5".
6. Do not predict what stays the same.
7. Keep a literal value that the reader must type and that fails visibly when wrong: a command, a path, a name.

## 6. Code comments

1. Write a comment only for what the code cannot show: a reason, a unit, a limit, a trap. Do not restate the code.
2. Give the reason, not who chose it or when. "Half of the engine's damage, so one hit leaves a sub working" is enough.
   The decision itself goes in `DESIGN.md`.
3. A file header says what the file is for and how to use it, in a few lines.
4. Unfinished work gets `TODO: <what, and why not now>`.
5. A deliberate simplification gets `shortcut: <the limit>, <when to upgrade>`.
6. `///` comments are the public script reference. They describe the call and may hold examples.

## 7. Guides

1. Before you write, look for the place where the reader will search. Add to that text instead of starting a new one.
2. Number the steps. Start each step with the verb and give one instruction per step.
3. Put the condition first: "If the game is running, restart it."
4. Put a warning before the step, and name the consequence. Always warn about a step that destroys something.
5. Write at most 20 words in a sentence. A command or path counts as one word.
6. Split sentences instead of joining them with a semicolon.
7. Describe only the route the reader takes.
8. Use a technical term only if the reader uses it too. Write an abbreviation in full at first use.
9. A copy of code in a guide names its source and changes with it.

## 8. Decisions and plans

1. `DESIGN.md` records each decision with who decided, the date and the reason.
2. When a decision is replaced, rewrite the entry. Keep the old choice only if someone would otherwise bring it back.
3. `NEXT.md` holds only what is still to do. Remove an item when it is built, and put its decisions in `DESIGN.md`.

## 9. Files and checking

1. A document is a Markdown file in the repository. Other copies are working copies.
2. Fewer documents is better than more documents. Delete a document that describes nothing current.
3. Each guide has one line in the README of its project: when to open it.
4. Git keeps the versions, so a document has no version number and no change list.
5. After a change to a guide, a reader without project knowledge reads it: can they follow it? A small AI model will do.
6. Then a strong model checks the guide against the code, and looks for what will go out of date first.
7. Apply a finding only if the reader gets stuck or does the wrong thing without the fix.
8. If only one statement changed, check that statement against the code and skip the rest.
9. The real test is a person who was not there and gets no help. Each question they must ask is an error in the guide.

## 10. In-game text and GM instructions

In-world names, dates and history are content here, so the "Current state" chapter does not apply to them.

**On the screen**

1. Pass each text that players see through the translation function: `_()` in Lua, `tr()` in C++.
2. Write it so that an untrained player understands it at a glance.
3. A warning says what happens to the sub or what to do, not only that something is wrong.

**Instructions for game masters**

4. Follow the "Guides" chapter. Use the exact button and station names from the screen.
