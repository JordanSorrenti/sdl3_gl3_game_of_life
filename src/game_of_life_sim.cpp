#include "game_of_life_sim.hpp"
#include <cassert>
#include <cstdio>
#include <glad/glad.h>
#include <stdlib.h>

int gridIdxForCoord(int w, int h, int x, int y) {
  // wraps around boundaries, assumes not outside by more than 1
  if (x == -1)
    x = w - 1;
  else if (x == w)
    x = 0;

  if (y == -1)
    y = h - 1;
  else if (y == h)
    y = 0;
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

void gridRandom(unsigned char *grid, int width, int height, unsigned int seed) {
  unsigned int current_seed = seed;
  // if (current_seed == 0) current_seed = 1; // wont overflow unless running
  // for multiple days (i think?)
  int bit_words_count = width * height / (sizeof(unsigned int) * 8);
  for (int i = 0; i < bit_words_count; i++) {
    // inline xorshift32, copied from wikipedia on 25/8/2025
    current_seed ^= current_seed << 13;
    current_seed ^= current_seed >> 17;
    current_seed ^= current_seed << 5;
    for (int b = 0; b < (int)(sizeof(unsigned int) * 8); b++) {
      int idx = i * sizeof(unsigned int) * 8 + b;
      // if bit b is set in randomised variable
      if (current_seed & (1 << b)) {
        grid[idx] = 255;
      } else {
        grid[idx] = 0;
      }
    }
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
    glDeleteTextures(1, &grid_texture);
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

void GameOfLifeSimCPU::randomiseGrid(unsigned int seed) {
  gridRandom(grid, width, height, seed);
  texture_needs_updating = true;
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

GameOfLifeSimGPU::~GameOfLifeSimGPU() {
  if (has_init) {
    free(cpu_grid);
    unsigned int texs[2] = {grid_texture, off_grid_texture};
    glDeleteTextures(2, &texs[0]);
    glDeleteProgram(prog);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
  }
}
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

  {

    const char *vert_str = ""
#ifdef __EMSCRIPTEN__
                           "#version 300 es\n"
#else
                           "#version 330 core\n"
#endif
                           "in vec2 vert_uv;\n"
                           "out vec2 uv;\n"
                           "void main(){\n"
                           "\tuv = vert_uv;\n"
                           "\tgl_Position = vec4((vert_uv * "
                           "vec2(2.0,2.0))-vec2(1.0,1.0), 0.0, 1.0);\n"
                           "}\n";

    const char *frag_str =
        ""
#ifdef __EMSCRIPTEN__
        "#version 300 es\n"
#else
        "#version 330 core\n"
#endif
        "in vec2 uv;\n"
        "out vec4 frag_color;\n"
        "uniform sampler2D grid_tex;\n"
        /*
"const ivec2 offsets[8] = ivec2[8]( ivec2(-1,-1), ivec2(0,-1), "
"ivec2(1,-1), ivec2(-1, 0), ivec2(1, 0), ivec2(-1, 1), ivec2(0, 1), "
"ivec2(1, 1) );\n"
        */
        "void main(){\n"
        "\tvec3 dead_color = vec3(0.0,0.0,0.0);\n"
        "\tvec3 alive_color = vec3(1.0,1.0,1.0);\n"
        "\tint neighbor_count = 0;\n"
        /*
"\tfor (int i = 0; i < 8; i++){\n"
"\t\tif (textureOffset(grid_tex, uv, offsets[i]).r != 0.0) "
"neighbor_count++;\n"
"\t}\n"
        */
        "\tif (textureOffset(grid_tex, uv, ivec2(-1,-1)).r != 0.0) "
        "neighbor_count++;\n"
        "\tif (textureOffset(grid_tex, uv, ivec2(0,-1)).r != 0.0) "
        "neighbor_count++;\n"
        "\tif (textureOffset(grid_tex, uv, ivec2(1,-1)).r != 0.0) "
        "neighbor_count++;\n"
        "\tif (textureOffset(grid_tex, uv, ivec2(-1,0)).r != 0.0) "
        "neighbor_count++;\n"
        "\tif (textureOffset(grid_tex, uv, ivec2(1,0)).r != 0.0) "
        "neighbor_count++;\n"
        "\tif (textureOffset(grid_tex, uv, ivec2(-1,1)).r != 0.0) "
        "neighbor_count++;\n"
        "\tif (textureOffset(grid_tex, uv, ivec2(0,1)).r != 0.0) "
        "neighbor_count++;\n"
        "\tif (textureOffset(grid_tex, uv, ivec2(1,1)).r != 0.0) "
        "neighbor_count++;\n"
        //"\tfloat aliveness = texture(grid_tex, uv).r;\n"
        "\tfloat aliveness = 0.0;\n"
        "\tfloat prev_aliveness = texture(grid_tex, uv).r;\n"
        "\tif (prev_aliveness == 1.0 && (neighbor_count == 2 || neighbor_count "
        "== 3)) aliveness = 1.0;\n"
        "\telse if (prev_aliveness == 0.0 && neighbor_count == 3) aliveness = "
        "1.0;\n"
        "\tfrag_color = vec4(aliveness, 0.0, 0.0, 1.0);\n"
        "}\n";

    {
      unsigned int vshad = glCreateShader(GL_VERTEX_SHADER);
      glShaderSource(vshad, 1, &vert_str, NULL);
      glCompileShader(vshad);

      unsigned int fshad = glCreateShader(GL_FRAGMENT_SHADER);
      glShaderSource(fshad, 1, &frag_str, NULL);
      glCompileShader(fshad);

      prog = glCreateProgram();
      glAttachShader(prog, vshad);
      glAttachShader(prog, fshad);
      glLinkProgram(prog);
      glUseProgram(prog);
      glDeleteShader(vshad);
      glDeleteShader(fshad);
      glUniform1i(glGetUniformLocation(prog, "grid_tex"), 0);
    }

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    {
      glGenBuffers(1, &vbo);
      glBindBuffer(GL_ARRAY_BUFFER, vbo);
      int uv_idx = glGetAttribLocation(prog, "vert_uv");
      glEnableVertexAttribArray(uv_idx);
      glVertexAttribPointer(uv_idx, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2,
                            NULL);
      glBufferData(
          GL_ARRAY_BUFFER, sizeof(float) * 6 * 2,
          (float[6][2]){{0, 0}, {1, 0}, {0, 1}, {0, 1}, {1, 0}, {1, 1}},
          GL_STATIC_DRAW);
    }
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

void GameOfLifeSimGPU::randomiseGrid(unsigned int seed) {
  gridRandom(cpu_grid, width, height, seed);
  updateGridFromCPUGrid();
}

void GameOfLifeSimGPU::iterate() {
  glBindFramebuffer(GL_FRAMEBUFFER, grid_framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         off_grid_texture, 0);
  glViewport(0, 0, width, height);
  glClearColor(0.0, 0.0, 0.0, 1.0);
  glClear(GL_COLOR_BUFFER_BIT);

  glUseProgram(prog);
  glBindVertexArray(vao);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, grid_texture);

  glDrawArrays(GL_TRIANGLES, 0, 6);

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  // glFlush();

  unsigned int swp = grid_texture;
  grid_texture = off_grid_texture;
  off_grid_texture = swp;
  current_iteration++;
}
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

void GameOfLifeSimGPU::updateGridFromCPUGrid() {
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, grid_texture);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RED,
                  GL_UNSIGNED_BYTE, cpu_grid);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  cpu_grid_needs_updating = false;
}
