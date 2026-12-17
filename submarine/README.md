# Submarine conversion: dev notes

Branch `submarine` = EE-2024.12.08 + our changes. Stay on this release: master uses the ECS object system.

- `guides/cpp-guide.md`, `guides/lua-guide.md`: the rules we follow.
- `tools/check.sh <file>`: checks one file against them (bash; on Windows use Git Bash). Needs luac5.3, luacheck, and a build in `../build` next to this repo.
- Build with the version pinned so builds can connect: `-DCPACK_PACKAGE_VERSION_MAJOR=2024 -DCPACK_PACKAGE_VERSION_MINOR=12 -DCPACK_PACKAGE_VERSION_PATCH=8`.
