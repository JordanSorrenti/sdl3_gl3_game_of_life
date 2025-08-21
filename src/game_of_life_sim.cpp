#include "game_of_life_sim.hpp"
#include <cassert>
#include <cstdio>
#include <stdlib.h>

int GameOfLifeSim::idxForCoord(int x, int y) {
  // might want to instead wrap around automatically?
  if (x < 0 || x >= grid_w || y < 0 || y > grid_h)
    return -1;
  return y * grid_w + x;
}

int GameOfLifeSim::neighborCount(int x, int y) {
  const int offsets[8][2] = {
      {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1},
  };
  int neighbor_count = 0;
  for (int offset_idx = 0; offset_idx < 8; offset_idx++) {
    int neighbor_x = x + offsets[offset_idx][0];
    int neighbor_y = y + offsets[offset_idx][1];
    neighbor_count += isAlive(neighbor_x, neighbor_y);
  }
  return neighbor_count;
}

GameOfLifeSim::GameOfLifeSim(int width, int height) {
  grid = (bool *)malloc(sizeof(bool) * width * height);
  off_grid = (bool *)malloc(sizeof(bool) * width * height);
  for (int i = 0; i < width * height; i++) {
    grid[i] = false;
  }
  grid_w = width;
  grid_h = height;
  current_iteration = 0;
}

GameOfLifeSim::~GameOfLifeSim() {
  free(grid);
  free(off_grid);
}

bool GameOfLifeSim::isAlive(int x, int y) {
  int idx = idxForCoord(x, y);
  if (idx < 0)
    return false;
  return grid[idx];
}

const bool *GameOfLifeSim::getGrid() { return (const bool *)grid; }

void GameOfLifeSim::setAlive(int x, int y) {
  int idx = idxForCoord(x, y);
  if (idx < 0)
    return;
  grid[idx] = true;
}

void GameOfLifeSim::setDead(int x, int y) {
  int idx = idxForCoord(x, y);
  if (idx < 0)
    return;
  grid[idx] = false;
}

void GameOfLifeSim::iterate() {
  for (int y = 0; y < grid_h; y++) {
    for (int x = 0; x < grid_w; x++) {
      int neighbor_count = neighborCount(x, y);
      int idx = idxForCoord(x, y);
      if (idx < 0)
        continue;
      bool to_alive = false;
      if (neighbor_count == 3 || (neighbor_count == 2 && isAlive(x, y))) {
        to_alive = true;
      }
      off_grid[idx] = to_alive;
    }
  }
  bool *tmp = grid;
  grid = off_grid;
  off_grid = tmp;
  current_iteration++;
}
int GameOfLifeSim::getCurrentIteration() { return current_iteration; }

void GameOfLifeSim::debugPrint() {
  char buf_storage[4096 + 2];
  assert(grid_w <= 4096);
  char *buf = buf_storage;
  buf[grid_w] = '\n';
  buf[grid_w + 1] = '\0';
  for (int y = grid_h - 1; y >= 0; y--) {
    for (int x = 0; x < grid_w; x++) {
      if (isAlive(x, y)) {
        buf[x] = '#';
      } else {
        buf[x] = '.';
      }
    }
    printf("%s", buf);
  }
}
