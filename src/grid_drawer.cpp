#include "grid_drawer.hpp"
#include <glad/glad.h>
#include <stdlib.h>

static void setup_grid_gl(unsigned int &prog, unsigned int &vbo,
                          unsigned int &vao, unsigned int &tex) {

  const char *vert_str = "#version 330 core\n"
                         "in vec2 vert_uv;\n"
                         "out vec2 uv;\n"
                         "void main(){\n"
                         "\tuv = vert_uv;\n"
                         "\tgl_Position = vec4((vert_uv * "
                         "vec2(2.0,2.0))-vec2(1.0,1.0), 0.0, 1.0);\n"
                         "}\n";

  const char *frag_str =
      "#version 330 core\n"
      "in vec2 uv;\n"
      "out vec4 frag_color;\n"
      "uniform sampler2D grid_tex;\n"
      "void main(){\n"
      "\tvec3 dead_color = vec3(0.0,0.0,0.0);\n"
      "\tvec3 alive_color = vec3(1.0,1.0,1.0);\n"
      "\tfloat aliveness = texture(grid_tex, uv).r;\n"
      "\tfrag_color = vec4(mix(dead_color, alive_color, aliveness),1.0);\n"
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
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 2,
                 (float[6][2]){{0, 0}, {1, 0}, {0, 1}, {0, 1}, {1, 0}, {1, 1}},
                 GL_STATIC_DRAW);
  }

  glGenTextures(1, &tex);
  // temp code to test texture
  {
  }
}

GridDrawer::GridDrawer(int w, int h) {
  grid_w = w;
  grid_h = h;
  setup_grid_gl(prog, vbo, vao, tex);
  tex_buf = (unsigned char *)malloc(w * h);
}
GridDrawer::~GridDrawer() { free(tex_buf); }

void GridDrawer::updateGrid(const bool *grid) {
  int grid_idxs = grid_w * grid_h;
  for (int i = 0; i < grid_idxs; i++) {
    if (grid[i]) {
      tex_buf[i] = 255;
    } else {
      tex_buf[i] = 0;
    }
  }
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, tex);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, grid_w, grid_h, 0, GL_RED,
               GL_UNSIGNED_BYTE, tex_buf);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

void GridDrawer::draw() {
  glUseProgram(prog);
  glBindVertexArray(vao);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, tex);
  glDrawArrays(GL_TRIANGLES, 0, 6);
}
