#include "game_of_life_sim.hpp"
#include <cassert>
#include <cstdio>
#include <glad/glad.h>
#include <stdlib.h>

int gridIdxForCoord(int w, int h, int x, int y) {
  // might want to instead wrap around automatically?
  if (x < 0 || x >= w || y < 0 || y > h)
    return -1;
  return y * w + x;
}

int gridNeighborCount(unsigned char *grid, int w, int h, int x, int y) {
  const int offsets[8][2] = {
      {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1},
  };
  int neighbor_count = 0;
  for (int offset_idx = 0; offset_idx < 8; offset_idx++) {
    int neighbor_x = x + offsets[offset_idx][0];
    int neighbor_y = y + offsets[offset_idx][1];
    neighbor_count += gridIsAlive(grid, w, h, neighbor_x, neighbor_y);
  }
  return neighbor_count;
}

bool gridIsAlive(unsigned char *grid, int w, int h, int x, int y) {
  int idx = gridIdxForCoord(w, h, x, y);
  if (idx < 0)
    return false;
  return grid[idx] == 255;
}

void gridDebugPrint(unsigned char *grid, int width, int height) {
  char buf_storage[4096 + 2];
  assert(width <= 4096);
  char *buf = buf_storage;
  buf[width] = '\n';
  buf[width + 1] = '\0';
  for (int y = height - 1; y >= 0; y--) {
    for (int x = 0; x < width; x++) {
      if (gridIsAlive(grid, width, height, x, y)) {
        buf[x] = '#';
      } else {
        buf[x] = '.';
      }
    }
    printf("%s", buf);
  }
}

int GameOfLifeSimCPU::idxForCoord(int x, int y) {
  return gridIdxForCoord(width, height, x, y);
}
int GameOfLifeSimCPU::neighborCount(int x, int y) {
  return gridNeighborCount(grid, width, height, x, y);
}

bool GameOfLifeSimCPU::isAlive(int x, int y) {
  return gridIsAlive(grid, width, height, x, y);
}

void GameOfLifeSimCPU::init(int width, int height) {
  grid = (unsigned char *)malloc(sizeof(bool) * width * height);
  off_grid = (unsigned char *)malloc(sizeof(bool) * width * height);
  for (int i = 0; i < width * height; i++) {
    grid[i] = false;
  }
  this->width = width;
  this->height = height;
  current_iteration = 0;
  has_init = true;
}

bool GameOfLifeSimCPU::hasInit() { return has_init; }

GameOfLifeSimCPU::~GameOfLifeSimCPU() {
  if (has_init) {
    free(grid);
    free(off_grid);
  }
}

void GameOfLifeSimCPU::setAlive(int x, int y) {
  int idx = idxForCoord(x, y);
  if (idx < 0)
    return;
  grid[idx] = 255;
  texture_needs_updating = true;
}

void GameOfLifeSimCPU::setDead(int x, int y) {
  int idx = idxForCoord(x, y);
  if (idx < 0)
    return;
  grid[idx] = 0;
}

void GameOfLifeSimCPU::iterate() {
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      int neighbor_count = neighborCount(x, y);
      int idx = idxForCoord(x, y);
      if (idx < 0)
        continue;
      unsigned char to_alive = 0;
      if (neighbor_count == 3 || (neighbor_count == 2 && isAlive(x, y))) {
        to_alive = 255;
      }
      off_grid[idx] = to_alive;
    }
  }
  unsigned char *tmp = grid;
  grid = off_grid;
  off_grid = tmp;
  current_iteration++;
  texture_needs_updating = true;
}

int GameOfLifeSimCPU::getCurrentIteration() { return current_iteration; }

unsigned int GameOfLifeSimCPU::getGridTexture() {
  if (texture_needs_updating) {
    if (grid_texture == 0) {
      glGenTextures(1, &grid_texture);
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, grid_texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED,
                 GL_UNSIGNED_BYTE, grid);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  }
  return grid_texture;
}

void GameOfLifeSimCPU::getGridArray(unsigned char *grid_out) {
  for (int i = 0; i < width * height; i++) {
    grid_out[i] = grid[i];
  }
}

void GameOfLifeSimCPU::debugPrint() { gridDebugPrint(grid, width, height); }

static void grid_gpu_clear_texture(unsigned int framebuffer,
                                   unsigned int tex_to_clear) {
  glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         tex_to_clear, 0);
  glClearColor(0.0, 0.0, 0.0, 1.0);
  glClear(GL_COLOR_BUFFER_BIT);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

GameOfLifeSimGPU::~GameOfLifeSimGPU() { free(cpu_grid); }
void GameOfLifeSimGPU::init(int width, int height) {
  this->width = width;
  this->height = height;
  cpu_grid = (unsigned char *)malloc(width * height);
  cpu_grid_needs_updating = true;
  current_iteration = 0;
  glGenFramebuffers(1, &grid_framebuffer);
  {
    unsigned int texs[2];
    glGenTextures(2, &texs[0]);
    glActiveTexture(GL_TEXTURE0);
    for (int i = 0; i < 2; i++) {
      unsigned int tex = texs[i];
      glBindTexture(GL_TEXTURE_2D, tex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED,
                   GL_UNSIGNED_BYTE, NULL);
      glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      grid_gpu_clear_texture(grid_framebuffer, tex);
    }
    grid_texture = texs[0];
    off_grid_texture = texs[1];
  }
  has_init = true;
}
bool GameOfLifeSimGPU::hasInit() { return has_init; }
bool GameOfLifeSimGPU::isAlive(int x, int y) {
  if (cpu_grid_needs_updating)
    updateCPUGrid();
  return gridIsAlive(cpu_grid, width, height, x, y);
}
void GameOfLifeSimGPU::setAlive(int x, int y) { updateTexel(x, y, 255); }
void GameOfLifeSimGPU::setDead(int x, int y) { updateTexel(x, y, 0); }
void GameOfLifeSimGPU::iterate() { current_iteration++; }
int GameOfLifeSimGPU::getCurrentIteration() { return current_iteration; }
unsigned int GameOfLifeSimGPU::getGridTexture() { return grid_texture; }

void GameOfLifeSimGPU::getGridArray(unsigned char *grid_out) {}
void GameOfLifeSimGPU::debugPrint() {
  if (cpu_grid_needs_updating)
    updateCPUGrid();
  gridDebugPrint(cpu_grid, width, height);
}

void GameOfLifeSimGPU::updateCPUGrid() {
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, grid_texture);
  glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_UNSIGNED_BYTE, (void *)cpu_grid);
  cpu_grid_needs_updating = true;
}

void GameOfLifeSimGPU::updateTexel(int x, int y, unsigned char value) {
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, grid_texture);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, 1, 1, GL_RED, GL_UNSIGNED_BYTE,
                  &value);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  cpu_grid_needs_updating = true;
}
