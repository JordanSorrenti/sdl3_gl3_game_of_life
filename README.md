## Makefile
- Makefile assumes you have the following things installed
    - SDL3
    - A c++ compiler
- Makefile also only does a desktop executable
## Cmake
- Cmake can be compiled with emscripten
    - would require emscripten to be installed 
    - use emcmake to make build dir
- cmake can also downlaod SDL source to compile with
    - use option "-D USE_SDL3_SYSTEM=OFF" to download source
    - automatically downloads source for emscripten build (can't use system lib)
