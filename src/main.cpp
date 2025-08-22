
#include "game_of_life_sim.hpp"
#include "grid_drawer.hpp"
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <glad/glad.h>

// GameOfLifeSim gsim(64, 64);
GameOfLifeSimCPU gsim = GameOfLifeSimCPU();

void imgui_menu() {
  if (!ImGui::Begin("info window")) {
    ImGui::End();
    return;
  }

  ImGui::Text("step %d", gsim.getCurrentIteration());
  if (ImGui::Button("play")) {
  }
  ImGui::SameLine();
  if (ImGui::Button("pause")) {
  }
  ImGui::SameLine();
  if (ImGui::Button("step")) {
    gsim.iterate();
  }

  ImGui::End();
}

int main() {
  SDL_Init(SDL_INIT_VIDEO);

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

  SDL_Window *window =
      SDL_CreateWindow("sdl3_game_of_life", 720, 480, SDL_WINDOW_OPENGL);
  SDL_GLContext glcontext = SDL_GL_CreateContext(window);

  gladLoadGLLoader((void *(*)(const char *))SDL_GL_GetProcAddress);

  ImGui::CreateContext();
  // ImGuiIO &io = ImGui::GetIO();

  ImGui_ImplSDL3_InitForOpenGL(window, glcontext);
  ImGui_ImplOpenGL3_Init("#version 130");

  gsim.init(64, 64);
  gsim.setAlive(0, 2);
  gsim.setAlive(1, 2);
  gsim.setAlive(2, 2);
  gsim.setAlive(2, 1);
  gsim.setAlive(1, 0);
  GridDrawer gdraw = GridDrawer();

  glClearColor(1.0, 0.0, 0.0, 1.0);
  int should_quit = 0;
  int last_printed_iteration = -1;
  unsigned int grid_texture;
  while (!should_quit) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      ImGui_ImplSDL3_ProcessEvent(&event);
      switch (event.type) {
      case SDL_EVENT_QUIT:
        should_quit = 1;
        break;
      }
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    // ImGui::ShowDemoWindow();
    imgui_menu();

    if (last_printed_iteration != gsim.getCurrentIteration()) {
      printf("Iteration %d:\n", gsim.getCurrentIteration());
      gsim.debugPrint();
      last_printed_iteration = gsim.getCurrentIteration();
      grid_texture = gsim.getGridTexture();
    }

    ImGui::Render();
    glClear(GL_COLOR_BUFFER_BIT);
    gdraw.draw(grid_texture);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);
  }

  return 0;
}
