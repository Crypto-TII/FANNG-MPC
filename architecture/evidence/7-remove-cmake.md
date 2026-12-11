# #7 evidence: stale CMake build removed

```
$ grep -rn "cmake-modules\|CMakeLists" (whole repo except .git, architecture/, pytorch-implementations/)
src/CMakeLists.txt:9:set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/cmake-modules)
$ ls src/cmake-modules
FindCryptoPP.cmake
FindMPIR.cmake
FindMPIRXX.cmake
```

- The only reference is `src/CMakeLists.txt` itself, and it points to `src/cmake-modules`, which does not exist, so that build could never find its modules.
- The project builds with `make` (`Makefile`, `src/Makefile`); the Docker image (#7) never used CMake for FANNG. Catch2's own CMake install is unrelated.
- Removed with `git rm`: `src/CMakeLists.txt` and `cmake-modules/` (3 files, used only by it). Both remain in history.

Same baseline: see the #7 verification run.
