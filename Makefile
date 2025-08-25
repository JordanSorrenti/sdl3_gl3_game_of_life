CFLAGS+= -g -Wall -Iextern/glad/include -Iextern/imgui
LIBS+= -lSDL3 -lm

all: build/main.out build_web/main.html

build/imgui.o: imgui_stu.cpp extern/imgui/*.cpp 
	mkdir -p build
	$(CXX) -c imgui_stu.cpp -o $@ -lSDL3 -lm

build/main.out: stu.cpp src/*.cpp build/imgui.o 
	$(CXX) $(CFLAGS) -o $@ stu.cpp build/imgui.o $(LIBS)

build_web/imgui.o: imgui_stu.cpp extern/imgui/*.cpp
	mkdir -p build_web
	emcc -Iextern/SDL3_includes -c imgui_stu.cpp -o $@

build_web/main.html: stu.cpp build_web/imgui.o src/*.cpp
	emcc -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH -Iextern/SDL3_includes -Iextern/glad/include -Iextern/imgui -o $@ stu.cpp build_web/imgui.o build_web/libSDL3.a -lm

FORCE:

run: build/main.out FORCE
	./build/main.out

clean: FORCE
	rm -rf build build_web

