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

void GameOfLifeSimCPU::debugPrint() {
  char buf_storage[4096 + 2];
  assert(width <= 4096);
  char *buf = buf_storage;
  buf[width] = '\n';
  buf[width + 1] = '\0';
  for (int y = height - 1; y >= 0; y--) {
    for (int x = 0; x < width; x++) {
      if (isAlive(x, y)) {
        buf[x] = '#';
      } else {
        buf[x] = '.';
      }
    }
    printf("%s", buf);
  }
}
