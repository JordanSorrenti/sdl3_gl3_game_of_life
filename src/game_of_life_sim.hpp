#ifndef GAME_OF_LIFE_SIM_H
#define GAME_OF_LIFE_SIM_H
/*
struct GameOfLifeSim {
  bool *grid, *off_grid;
  int grid_w, grid_h;
  int current_iteration;

  GameOfLifeSim(int width, int height);
  ~GameOfLifeSim();
  bool isAlive(int x, int y);
  const bool *getGrid();
  void setAlive(int x, int y);
  void setDead(int x, int y);
  void iterate();
  int getCurrentIteration();
  void debugPrint();

private:
  int idxForCoord(int x, int y);
  int neighborCount(int x, int y);
};
*/

int gridIdxForCoord(int w, int h, int x, int y);
int gridNeighborCount(unsigned char *grid, int w, int h, int x, int y);
bool gridIsAlive(unsigned char *grid, int w, int h, int x, int y);

class GameOfLifeSim {
public:
  virtual void init(int width, int height) = 0;
  virtual bool hasInit() = 0;
  virtual bool isAlive(int x, int y) = 0;
  virtual void setAlive(int x, int y) = 0;
  virtual void setDead(int x, int y) = 0;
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
  virtual void init(int width, int height);
  virtual bool hasInit();
  virtual bool isAlive(int x, int y);
  virtual void setAlive(int x, int y);
  virtual void setDead(int x, int y);
  virtual void iterate();
  virtual int getCurrentIteration();

  // uploads pending data to texture if needed before returning
  virtual unsigned int getGridTexture();

  virtual void getGridArray(unsigned char *grid_out);
  virtual void debugPrint();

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
/*
class GameOfLifeSimGPU : GameOfLifeSim {
private:
  int current_iteration;
  int width, height;
  unsigned int grid_texture;
  // TODO add other stuff (shader prog and whatever)
};
*/

#endif
