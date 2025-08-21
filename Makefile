CFLAGS+= -g -Wall -Iextern/glad/include -Iextern/imgui
LIBS+= -lSDL3 -lm

all: main.out

imgui.o: imgui_stu.cpp extern/imgui/*.cpp
	$(CXX) -c imgui_stu.cpp -o $@ -lSDL3 -lm

main.out: stu.cpp src/*.cpp imgui.o
	$(CXX) $(CFLAGS) -o $@ stu.cpp imgui.o $(LIBS)

FORCE:

run: main.out FORCE
	./main.out

clean: FORCE
	rm -f main.out imgui.o

