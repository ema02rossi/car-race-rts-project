#ifndef GLOBALS_H
#define GLOBALS_H

#include "ptask.h"
#include <semaphore.h>

#define MAX_TASKS 1000  // maximum number of tasks allowed

#define WIDTH 5801  //matrix dimension 4801
#define HEIGHT 3701 //2701

#define W 1600  //screen dimensions
#define H 900

#define MAX_CAR 10   //maximum number of cars

#define MAX_NUM_OBSTACLES 1000  //maximum number of obstacles

#define TOP_SPEED 70.0f    //maximum car velocity in km/h 

#define AVERAGE_REAL_CAR_WIDTH 3.8f   //average real car width assuming as a model a fiat panda

#define WIDTH_CAR 59
#define HEIGHT_CAR 26

#define LENGTH_OBSTACLE (WIDTH_CAR)

#define PIXEL_TOP_SPEED ((TOP_SPEED / 3.6) * (WIDTH_CAR / AVERAGE_REAL_CAR_WIDTH)) //top speed in pixel  

#define PERIOD 30 //period in milliseconds 


extern int matrix[HEIGHT][WIDTH]; 

struct car_status {
    float position_x;   //float to keep sub-pixel movement between periods
    float position_y;
    float orientation;  //it has to be expressed in degree (value between 0 and 360)
    float speed;
    float steering_angle; //steering angle in degree
    float steering_radius;
    int pixel_steering_radius;
    float velocity_center_x; //position of the velocity center in meters
    float velocity_center_y;
    float angular_velocity; //angular velocity around the velocity center
};

extern struct car_status my_car[MAX_CAR];

extern int num_obstacles;

struct obstacle{   //to define the obstacle position
    int x_o;  //absolute position of the obstacle
    int y_o;
    int list_position;  // to specify the position inside the list
};

extern struct obstacle obstacle_vector[MAX_NUM_OBSTACLES];

struct task_par {
    int arg; // task argument
    long wcet; // task WCET in us
    int period; // task period in ms
    int deadline; // relative deadline in ms
    int priority; // task priority in [0,99]
    int dmiss; // number of deadline misses
    struct timespec at; // next activation time
    struct timespec dl; // current absolute deadline
    pthread_t tid; // thread id
    sem_t tsem; // activation semaphore
};

extern struct task_par tp[MAX_TASKS];

extern long int num_cycles;

#endif