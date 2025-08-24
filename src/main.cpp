
#include "game_of_life_sim.hpp"
#include "grid_drawer.hpp"
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <glad/glad.h>
#include <stdlib.h>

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

const int MIN_GRID_DIMENSION = 16;
const int MAX_GRID_DIMENSION = 4096;

void sim_start(int width, int height, int impl) {
  if (impl == GAME_OF_LIFE_SIM_GPU)
    gsim = new GameOfLifeSimGPU;
  else
    gsim = new GameOfLifeSimCPU;
  gsim->init(width, height);
  gsim->setAlive(0, 2);
  gsim->setAlive(1, 2);
  gsim->setAlive(2, 2);
  gsim->setAlive(2, 1);
  gsim->setAlive(1, 0);
}

void sim_exit() { delete gsim; }

void sim_iter() {
  Uint64 start_tick = SDL_GetTicksNS();
  gsim->iterate();
  Uint64 end_tick = SDL_GetTicksNS();
  last_iter_time_ns = end_tick - start_tick;
  play_last_tick = end_tick;
}

// copied from wikipedia on 25/8/2025
unsigned int xorshift_32(unsigned int seed) {
  unsigned int rand_val = seed;
  rand_val ^= rand_val << 13;
  rand_val ^= rand_val >> 17;
  rand_val ^= rand_val << 5;
  return rand_val;
}

void sim_random() {
  // get randomized bit array
  unsigned int current_seed = SDL_GetTicks();
  // if (initial_seed == 0) initial_seed = 1; // wont overflow unless running
  // for multiple days (i think?)
  int bit_words_count = size[0] * size[1] / (sizeof(unsigned int) * 8);
  /*
  unsigned int *bit_buffer =
      (unsigned int *)malloc(bit_words_count * sizeof(unsigned int));
  bit_buffer[0] = xorshift_32(initial_seed);
  */
  for (int i = 0; i < bit_words_count; i++) {
    current_seed = xorshift_32(current_seed);
    // bit_buffer[i] = xorshift_32(bit_buffer[i - 1]);
    for (int b = 0; b < (int)(sizeof(unsigned int) * 8); b++) {
      int idx = i * sizeof(unsigned int) * 8 + b;
      int x = idx % size[0];
      int y = idx / size[0];
      // if bit b is set in random value
      if (current_seed & (1 << b)) {
        gsim->setAlive(x, y);
      } else {
        gsim->setDead(x, y);
      }
    }
  }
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
    ImGui::Text("Iteration ms: %lu.%lu", last_iter_time_ns / 1000000,
                last_iter_time_ns - ((last_iter_time_ns / 1000000) * 1000000));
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
  /*
  int iter_count = 0;
  while ((curr_tick - play_last_tick) > target_frame_time &&
         iter_count < max_iters_per_frame) {
    sim_iter();
    iter_count++;
    curr_tick = SDL_GetTicksNS();
  }
  */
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

  GridDrawer gdraw = GridDrawer();
  /* for testing using renderdoc on first frame
  sim_start(64, 64);
  sim_active = true;
  currently_playing = true;
  */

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

    ImGui::ShowDemoWindow();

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

    glViewport(0, 0, 720, 480);
    ImGui::Render();
    glClearColor(1.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);
    if (sim_active)
      gdraw.draw(grid_texture);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);
  }

  return 0;
}
