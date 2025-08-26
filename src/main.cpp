
#include "game_of_life_sim.hpp"
#include "grid_drawer.hpp"
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <glad/glad.h>
#include <stdlib.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#include <SDL3/SDL_main.h>
#endif

enum {
  GAME_OF_LIFE_SIM_CPU,
  GAME_OF_LIFE_SIM_GPU,
};

GameOfLifeSim *gsim;
int iterations_per_second = 10;
bool currently_playing = false;
Uint64 last_iter_time_ns = 0;
Uint64 play_last_tick = 0;
Uint64 target_frame_time = 100000000; // 100ms
Uint64 play_counter = 0;
int max_iters_per_frame = 1;
int frame_rate = 60;
bool sim_active = false;
int size[2] = {64, 64};
int game_of_life_impl = GAME_OF_LIFE_SIM_CPU;
int screen_width = 720, screen_height = 480;

const int MIN_GRID_DIMENSION = 16;
#ifdef __EMSCRIPTEN__
const int MAX_GRID_DIMENSION = 2048;
#else
const int MAX_GRID_DIMENSION = 4096;
#endif

void sim_random() { gsim->randomiseGrid(SDL_GetTicks()); }

void sim_start(int width, int height, int impl) {
  if (impl == GAME_OF_LIFE_SIM_GPU)
    gsim = new GameOfLifeSimGPU;
  else
    gsim = new GameOfLifeSimCPU;
  gsim->init(width, height);
  sim_random();
}

void sim_exit() { delete gsim; }

void sim_iter() {
  Uint64 start_tick = SDL_GetTicksNS();
  gsim->iterate();
  Uint64 end_tick = SDL_GetTicksNS();
  last_iter_time_ns = end_tick - start_tick;
  play_last_tick = end_tick;
}

void imgui_sim_start_menu() {
  if (!ImGui::Begin("start window")) {
    ImGui::End();
    return;
  }
  ImGui::RadioButton("cpu impl", &game_of_life_impl, GAME_OF_LIFE_SIM_CPU);
  ImGui::SameLine();
  ImGui::RadioButton("gpu impl", &game_of_life_impl, GAME_OF_LIFE_SIM_GPU);
  if (ImGui::InputInt2("width, height", size)) {
    for (int i = 0; i < 2; i++) {
      if (size[i] < MIN_GRID_DIMENSION)
        size[i] = MIN_GRID_DIMENSION;
      else if (size[i] > MAX_GRID_DIMENSION)
        size[i] = MAX_GRID_DIMENSION;
    }
  }
  if (ImGui::Button("Start")) {
    sim_start(size[0], size[1], game_of_life_impl);
    sim_active = true;
    play_counter = SDL_GetTicksNS();
  }
  ImGui::End();
}

void imgui_sim_active_menu() {
  if (!ImGui::Begin("info window")) {
    ImGui::End();
    return;
  }
  if (ImGui::Button("Exit sim")) {
    sim_exit();
    sim_active = false;
    ImGui::End();
    return;
  }

  ImGui::Text("step %d", gsim->getCurrentIteration());
  bool to_play = currently_playing;

  if (currently_playing)
    ImGui::BeginDisabled();
  if (ImGui::Button("play")) {
    to_play = true;
    play_counter = SDL_GetTicksNS();
  }
  if (currently_playing)
    ImGui::EndDisabled();
  else
    ImGui::BeginDisabled();
  ImGui::SameLine();
  if (ImGui::Button("pause")) {
    to_play = false;
  }
  if (!currently_playing)
    ImGui::EndDisabled();
  else
    ImGui::BeginDisabled();
  ImGui::SameLine();
  if (ImGui::Button("step")) {
    // gsim.iterate();
    sim_iter();
  }
  if (currently_playing)
    ImGui::EndDisabled();
  if (last_iter_time_ns != 0) {
    ImGui::SameLine();
    ImGui::Text("Iteration ms: %lu.%lu",
                (unsigned long)(last_iter_time_ns / 1000000),
                (unsigned long)(last_iter_time_ns -
                                ((last_iter_time_ns / 1000000) * 1000000)));
  }

  if (currently_playing != to_play)
    currently_playing = to_play;

  ImGui::Text("Iterations per second:");
  if (ImGui::InputInt("##iterations_per_second", &iterations_per_second)) {
    if (iterations_per_second < 1)
      iterations_per_second = 1;
    max_iters_per_frame = (iterations_per_second / frame_rate) +
                          ((iterations_per_second % frame_rate) != 0 ? 1 : 0);
    target_frame_time = 1000000000 /* 1s */ / iterations_per_second;
  }

  if (ImGui::Button("Randomise grid")) {
    sim_random();
  }

  ImGui::End();
}

void play_sim() {
  Uint64 curr_tick = SDL_GetTicksNS();
  Uint64 play_counter_diff = curr_tick - play_counter;
  int iters = play_counter_diff / target_frame_time;
  if (iters > max_iters_per_frame) {
    iters = max_iters_per_frame;
    play_counter = curr_tick;
  } else {
    play_counter += target_frame_time * iters;
  }
  for (int i = 0; i < iters; i++) {
    sim_iter();
  }
}

SDL_Window *window;
SDL_GLContext glcontext;
GridDrawer *gdraw;
int last_printed_iteration;
unsigned int grid_texture;
int should_quit;

void main_loop();

int main() {
  SDL_Init(SDL_INIT_VIDEO);

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

  window = SDL_CreateWindow("sdl3_game_of_life", screen_width, screen_height,
                            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
  glcontext = SDL_GL_CreateContext(window);

  gladLoadGLLoader((void *(*)(const char *))SDL_GL_GetProcAddress);

  ImGui::CreateContext();

  ImGui_ImplSDL3_InitForOpenGL(window, glcontext);
  ImGui_ImplOpenGL3_Init();

  gdraw = new GridDrawer();

  last_printed_iteration = -1;
  grid_texture = 0;
#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop(main_loop, 0, 1);
#else
  should_quit = 0;
  while (!should_quit) {
    main_loop();
  }
#endif

  return 0;
}

void main_loop() {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    ImGui_ImplSDL3_ProcessEvent(&event);
    switch (event.type) {
    case SDL_EVENT_WINDOW_RESIZED:
      screen_width = event.window.data1;
      screen_height = event.window.data2;
      break;
    case SDL_EVENT_QUIT:
#ifdef __EMSCRIPTEN__
      emscripten_cancel_main_loop(); /* this should "kill" the app. */
#else
      should_quit = 1;
#endif
      break;
    }
  }

  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplSDL3_NewFrame();
  ImGui::NewFrame();

  // ImGui::ShowDemoWindow();

  if (!sim_active) {
    imgui_sim_start_menu();
  }

  if (sim_active) {
    imgui_sim_active_menu();
    if (sim_active) {

      if (currently_playing) {
        play_sim();
      }

      if (last_printed_iteration != gsim->getCurrentIteration()) {
        // printf("Iteration %d:\n", gsim->getCurrentIteration());
        // gsim->debugPrint();
        last_printed_iteration = gsim->getCurrentIteration();
        grid_texture = gsim->getGridTexture();
      }
    }
  }

  glViewport(0, 0, screen_width, screen_height);
  ImGui::Render();
  glClearColor(1.0, 0.0, 0.0, 1.0);
  glClear(GL_COLOR_BUFFER_BIT);
  if (sim_active)
    gdraw->draw(grid_texture);
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
  SDL_GL_SwapWindow(window);
}
