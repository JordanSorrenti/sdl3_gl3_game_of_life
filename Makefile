CFLAGS+= -g -Wall -Iextern/glad/include -Iextern/imgui
LIBS+= -lSDL3 -lm

all: build/main.out

build:
	mkdir build

build/imgui.o: imgui_stu.cpp extern/imgui/*.cpp build
	$(CXX) -c imgui_stu.cpp -o $@ -lSDL3 -lm

build/main.out: stu.cpp src/*.cpp build/imgui.o 
	$(CXX) $(CFLAGS) -o $@ stu.cpp build/imgui.o $(LIBS)

FORCE:

run: build/main.out FORCE
	./build/main.out

clean: FORCE
	rm -rf build

