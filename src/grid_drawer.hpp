#ifndef GRID_DRAWER_H
#define GRID_DRAWER_H

struct GridDrawer {
  // int grid_w, grid_h;
  unsigned int prog, vbo, vao; // tex;
  // unsigned char *tex_buf;
  GridDrawer();
  //~GridDrawer();

  // void updateGrid(const bool *grid);
  void draw(unsigned int grid_texture);
};

#endif
