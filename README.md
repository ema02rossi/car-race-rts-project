# RTS Project – Car Racing Simulation

Real-time simulation in C of 10 cars on an oval race track with kerbs, built with the **Allegro 4** graphics library and POSIX periodic tasks (`pthread`) scheduled with **SCHED_FIFO**.
One car is driven by the user with the keyboard, while the other 9 drive autonomously using simulated "lidar" sensors.

---

## Requirements

- Linux (tested on Ubuntu 24.04 with GNOME on Wayland)
- `gcc` and `make`
- Allegro 4 (development package):

```bash
sudo apt install build-essential liballegro4-dev
```

- Python 3 with `matplotlib` (optional, only to regenerate the deadline-miss plots)

---

## Build and run

```bash
git clone https://github.com/ema02rossi/car-race-rts-project.git
cd car-race-rts-project
make main
sudo ./main
```

- The `all` target in the `makefile` is commented out, so `make main` must be specified explicitly. `make clean` removes the object files and the executable.
- **`sudo` is required**: tasks are created with the `SCHED_FIFO` policy, which needs root privileges. Without `sudo` thread creation fails.
- At startup the program loads the track matrix (about 21 million values), so the window appears after a few seconds.
- The tasks print a lot of debug messages to the terminal. To keep it clean, redirect the output to a file:

```bash
sudo ./main > log.txt
```

  On exit, the number of deadline misses of each task and the total number of cycles are printed at the end of the log.

---

## Controls

| Key / action         | Effect                                                               |
|----------------------|----------------------------------------------------------------------|
| `W`                  | accelerate the red car (car 0)                                       |
| `S`                  | brake / reverse                                                      |
| `A` / `D`            | steer left / right                                                   |
| `Enter`              | move the camera to the next car                                      |
| `Backspace`          | move the camera to the previous car                                  |
| left click           | add an obstacle at the clicked point (on the asphalt only)           |
| `Esc`                | quit the program                                                     |

Before using the keyboard, click on the game window to give it focus.

---

## Rules and behaviour

There is no win condition: it is a simulation where you drive freely around the track together with the autonomous cars.

- **Cars**: there are 10 of them (`MAX_CAR`). They start side by side in two rows on the top straight, facing right. Colours repeat every 5 cars: red, yellow, green, grey, Formula 1. **Car 0 (red)** is the one driven by the user and is the one in view at startup.
- **Camera**: the camera follows the selected car, which stays at the centre of the screen while the track scrolls.
- **Physics**: top speed 70 km/h, steering up to 45°, kinematic model based on the instantaneous centre of rotation. If `W`/`S` are not pressed the car slows down due to friction; if `A`/`D` are not pressed the steering returns to straight.
- **Autonomous driving**: each autonomous car reads 5 distance sensors (front, ±10°, ±30°). It accelerates when the road ahead is clear, brakes when an obstacle is close and steers towards the side with more space.
- **Collisions**: leaving the track onto the grass, hitting an obstacle or another car causes a backward bounce. Obstacles added with the mouse are also detected by the sensors of the autonomous cars, which try to avoid them.

---

## File structure

### Game sources

| File | Contents |
|------|----------|
| `main.c` | Entry point: loads the track from file, initialises Allegro (1600×900 window), places the cars and creates the periodic tasks (one physical task per car + one graphic task). Prints the deadline misses at the end. |
| `physical.c` / `physical.h` | Car physics: acceleration, steering, position update, collision detection, lidar sensors (`read_sensor`), autonomous driving (`autonomous`), automatic physical task (`physical_task`) and keyboard-driven manual task (`physical_task_manual`). |
| `graphic.c` / `graphic.h` | Graphic task: draws the portion of the track around the car in view, the rotated cars and the obstacles; handles camera switching and adding obstacles with the mouse. |
| `ptask.c` / `ptask.h` | Periodic task library: thread creation with priority and scheduling policy, management of activation times, deadlines and deadline-miss counting. |
| `globals.c` / `globals.h` | Constants (track and screen size, number of cars, task period = 30 ms, top speed…) and shared data structures (car state, obstacles, task parameters, track matrix). |
| `makefile` | Build rules (`make main`, `make clean`). |

### Tracks

Tracks are integer matrices stored in text files, one value per pixel:

| Value | Meaning |
|-------|---------|
| `0` | grass (off track) |
| `1` | asphalt |
| `2` / `3` | red / white kerb |
| `4` | decorative dots in the infield |

| File | Contents |
|------|----------|
| `autodromo_cordolato.txt` | Oval race track with kerbs, 5801×3701. **This is the track used by the game.** |
| `ellisse.txt` | Elliptical track, 5801×3701 (compatible with the current size). |
| `autodromo.txt` | Older version of the race track, 4801×2701: **not compatible** with the current `WIDTH`/`HEIGHT` values in `globals.h`. |
| `carico_pista.c` | Track generator: contains the functions for circular, elliptical and race-track layouts and writes `autodromo_cordolato.txt`. Built separately: `gcc carico_pista.c -o carico_pista -lm`. |
| `carico_pista` | Pre-built executable of the generator. |

To change track, edit the file name in the `Initialize_matrix("autodromo_cordolato.txt")` call in `main.c` and rebuild.

### Images

| File | Contents |
|------|----------|
| `red_car.bmp`, `yellow_car.bmp`, `green_car.bmp`, `grey_car.bmp`, `formula1_car.bmp` | Car sprites loaded by the game (scaled down to 10% when drawn). |
| `obstacle.bmp` | Obstacle sprite. |
| `*.png`, `formula1_car.jpg` | Original versions of the images, not used directly by the program (Allegro 4 loads the `.bmp` files). |

### Performance analysis

| File | Contents |
|------|----------|
| `graph_generator.py` | Python script that plots the percentage of deadline misses as the period varies (1–30 ms). |
| `dmiss_graphic_task.png` | Result for the graphic task: 100% misses up to 7 ms, below 1% from about 25 ms. |
| `dmiss_physical_task.png` | Result for the physical task: practically 0% already from 3 ms. |

### Build outputs

`main` (game executable) and the `*.o` object files. The `graphic` executable comes from an earlier build and is not used by the `makefile`.

---

## Tunable parameters

| Where | Parameter | Effect |
|-------|-----------|--------|
| `main.c` | `int manual = 1` | with `0`, car 0 also drives autonomously |
| `globals.h` | `MAX_CAR` | number of cars |
| `globals.h` | `PERIOD` | task period in ms (default 30) |
| `globals.h` | `TOP_SPEED` | top speed in km/h |
| `physical.c` | `ACCELERATION_TIME`, `DUMPA_MAX_VELOCITY` | acceleration responsiveness |
| `physical.c` | `SMAX`, `K`, `LIDAR_*_ANGLE` | sensor range and steering gain of the autonomous cars |
