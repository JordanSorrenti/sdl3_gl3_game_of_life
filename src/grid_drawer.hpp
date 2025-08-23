#ifndef GRID_DRAWER_H
#define GRID_DRAWER_H

struct GridDrawer {
  unsigned int prog, vbo, vao;

  GridDrawer();
  ~GridDrawer();
  void draw(unsigned int grid_texture);
};

#endif
