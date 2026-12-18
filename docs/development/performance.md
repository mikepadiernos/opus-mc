# Build performance

The repository includes an `ftime-trace` CMake preset for build-time analysis
with Clang and ClangBuildAnalyzer.

> [!NOTE]
>
> ClangBuildAnalyzer and an external Clang installation are additional tools,
> not requirements for normal builds.

## Prerequisites

Install ClangBuildAnalyzer and an appropriate Clang toolchain. The existing KDE
build dependencies and CMake environment also apply. The preset selects
`/usr/bin/clang` and `/usr/bin/clang++`.

## Capture a trace

Configure and build the `ftime-trace` preset:

```sh
cmake --preset ftime-trace
(
  cd tools/analysis
  ClangBuildAnalyzer --start ../../build-ftime-trace
)
cmake --build --preset ftime-trace
(
  cd tools/analysis
  ClangBuildAnalyzer --stop ../../build-ftime-trace \
    ../../build-ftime-trace/build-ftime.bin
  ClangBuildAnalyzer --analyze ../../build-ftime-trace/build-ftime.bin \
    > ../../build-ftime-trace/analysis.txt
)
```

Run ClangBuildAnalyzer from `tools/analysis/` so it discovers the reporting
settings in `ClangBuildAnalyzer.ini`. Trace output and analysis stay inside the
ignored `build-ftime-trace/` directory rather than cluttering the repository
root.

## Reference

ClangBuildAnalyzer is documented at
[aras-p.info](https://aras-p.info/blog/2019/09/28/Clang-Build-Analyzer/).
