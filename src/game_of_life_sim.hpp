#ifndef GAME_OF_LIFE_SIM_H
#define GAME_OF_LIFE_SIM_H

int gridIdxForCoord(int w, int h, int x, int y);
int gridNeighborCount(unsigned char *grid, int w, int h, int x, int y);
bool gridIsAlive(unsigned char *grid, int w, int h, int x, int y);

class GameOfLifeSim {
public:
  virtual ~GameOfLifeSim() {};
  virtual void init(int width, int height) = 0;
  virtual bool hasInit() = 0;
  virtual bool isAlive(int x, int y) = 0;
  virtual void setAlive(int x, int y) = 0;
  virtual void setDead(int x, int y) = 0;
  virtual void randomiseGrid(unsigned int seed) = 0;
  virtual void iterate() = 0;
  virtual int getCurrentIteration() = 0;

  // uploads pending data to texture if needed before returning
  virtual unsigned int getGridTexture() = 0;

  virtual void getGridArray(unsigned char *grid_out) = 0;
  virtual void debugPrint() = 0;
};

class GameOfLifeSimCPU final : public GameOfLifeSim {
public:
  ~GameOfLifeSimCPU();
  void init(int width, int height);
  bool hasInit();
  bool isAlive(int x, int y);
  void setAlive(int x, int y);
  void setDead(int x, int y);
  void randomiseGrid(unsigned int seed);
  void iterate();
  int getCurrentIteration();

  // uploads pending data to texture if needed before returning
  unsigned int getGridTexture();

  void getGridArray(unsigned char *grid_out);
  void debugPrint();

private:
  int current_iteration;
  int width, height;
  // grid is double buffered, needed for iteration
  unsigned char *grid, *off_grid;
  unsigned int grid_texture;
  bool has_init;
  bool texture_needs_updating;

  int idxForCoord(int x, int y);
  int neighborCount(int x, int y);
};
class GameOfLifeSimGPU final : public GameOfLifeSim {
public:
  ~GameOfLifeSimGPU();
  void init(int width, int height);
  bool hasInit();
  bool isAlive(int x, int y);
  void setAlive(int x, int y);
  void setDead(int x, int y);
  void randomiseGrid(unsigned int seed);
  void iterate();
  int getCurrentIteration();
  unsigned int getGridTexture();

  void getGridArray(unsigned char *grid_out);
  void debugPrint();

private:
  int current_iteration;
  int width, height;
  unsigned int grid_texture, off_grid_texture;
  unsigned int grid_framebuffer;
  unsigned int prog, vao, vbo;
  unsigned char *cpu_grid;
  bool cpu_grid_needs_updating;
  bool has_init;

  void updateCPUGrid();
  void updateTexel(int x, int y, unsigned char value);
  void updateGridFromCPUGrid();
};

#endif
