# Project Instructions

@~/Library/Projects/CLAUDE.md

## Project

The application name is **Plasma Opus Mail Client**. Its short name is
`opus-mc`.

## CI

`.github/workflows/ci.yml` runs on pushes and pull requests to `develop`,
`review`, and `main`. Branch protection on those branches requires a pull
request and both jobs to pass; only `develop` also requires the pull request's
branch to be up to date:

- `lint`: `pre-commit run --all-files --show-diff-on-failure`
- `build`: on `archlinux:latest`,
  `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON`,
  `cmake --build build`, then
  `ctest --output-on-failure --no-tests=error -R 'folderaccordiontest|messageformattabbartest|maintoolbaractionstest|sidebarpresentationtest|featureworkspacestacktest|settingspagelisttest'`
  with `QT_QPA_PLATFORM=offscreen`

Promotions leave merge commits on `review` and `main` that `develop` never
contains, so the three branches match by content rather than by commit. Do not
push to them directly to realign their commits.
