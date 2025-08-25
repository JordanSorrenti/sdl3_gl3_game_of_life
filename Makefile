CFLAGS+= -g -Wall -Iextern/glad/include -Iextern/imgui
LIBS+= -lSDL3 -lm

all: build_make/main.out

build_make/imgui.o: imgui_stu.cpp extern/imgui/*.cpp 
	mkdir -p build_make
	$(CXX) -c imgui_stu.cpp -o $@ -lSDL3 -lm

build_make/main.out: stu.cpp src/*.cpp build_make/imgui.o 
	$(CXX) $(CFLAGS) -o $@ stu.cpp build_make/imgui.o $(LIBS)

FORCE:

run: build_make/main.out FORCE
	./build_make/main.out

clean: FORCE
	rm -rf build build_make build_web

