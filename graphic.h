void draw_obstacles(BITMAP *obstacle_bpm, int x_f, int y_f);
void focus(int x_f, int y_f);
int check_obstacle_compatibility(int x_f, int y_f);
void obstacle_add(int x, int y);
void* graphic_task(void* arg);
void crash(int id, int x_car, int y_car);
int check_car_compatibility(int id);
void switch_focus (int id);
void draw_border(int id, int x_car, int y_car);