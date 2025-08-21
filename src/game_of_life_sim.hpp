#ifndef GAME_OF_LIFE_SIM_H
#define GAME_OF_LIFE_SIM_H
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
#endif
