# Project Instructions

@~/Library/Projects/CLAUDE.md

## Project

The application name is **Plasma Opus Mail Client**. Its short name is
`opus-mc`.

## CI

`.github/workflows/ci.yml` runs on pushes and pull requests to `develop`,
`review`, and `main`. Branch protection on those branches requires both jobs to
pass on an up-to-date branch:

- `lint`: `pre-commit run --all-files --show-diff-on-failure`
- `build`: on `archlinux:latest`,
  `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON`,
  `cmake --build build`, then
  `ctest --output-on-failure --no-tests=error -R 'folderaccordiontest|messageformattabbartest'`
  with `QT_QPA_PLATFORM=offscreen`
