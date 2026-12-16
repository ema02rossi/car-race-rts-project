/*------------------------------------------------------------------------------
physical_task.c
------------------------------------------------------------------------------*/

#include <allegro.h>
#include "ptask.h"
#include <stdio.h>
#include <math.h>
#include <semaphore.h>
#include "globals.h"
#include "physical.h"

//PARAMETRI PER DEFINIRE LA FISICA

# define M_PI		3.14159265358979323846	/* pi */

#define MAX_STEERING_ANGLE 45   //max steering angle in degree
#define MINIMUM_ACTIVATION_ANGLE 5  //minimum angle to activate the steering process in order to avoid overflow
#define FRAC_WHEEL_DISTANCE (5.0/6)
#define WHEELS_DISTANCE (FRAC_WHEEL_DISTANCE * 3.8) //avarage_real_car_width;    //anterior and posterior wheels' distance in meters
#define PIXEL_WHEELS_DISTANCE (WHEELS_DISTANCE * (80/3.8))  //(width_car / avarage_real_car_width);   //same quantity in pixel
#define TIME_STEP (PERIOD*0.001)    //it is a good idea to put it equal to the period (parameter for the integration)
#define DUMPING_FACTOR_VELOCITY 0.95    //dumping factor to emulate track friction
#define DUMPING_FACTOR_STEERING 0.5 //dumping factor to emulate steering dumping to 0
#define DEGREE_TO_RADIANT (M_PI / 180)

#define DUMPA_MAX_VELOCITY 0.5  //parametro di debug per tarare la velocità massima giusta
#define VELOCITY_RATE_UP (DUMPA_MAX_VELOCITY * (PIXEL_TOP_SPEED * TIME_STEP) / ACCELERATION_TIME)   //how much speed should we add for each 'w' in the keyboard buffer
#define VELOCITY_RATE_DOWN (DUMPA_MAX_VELOCITY * (PIXEL_TOP_SPEED * TIME_STEP) / DECELERATION_TIME) //float(pixel_top_speed) / (deceleration_time * keypressed_per_seconds); //how much speed should we add for each 's' in the keyboard buffer
#define STEERING_TIME 1 // time to steer from 5 to 30 degrees 1 guida normale
#define STEERING_VELOCITY_RATE (TIME_STEP * (MAX_STEERING_ANGLE - MINIMUM_ACTIVATION_ANGLE) / STEERING_TIME)    // same value for left and right
#define ACCELERATION_TIME 3 //time in seconds to achieve 0-100 km/h
#define DECELERATION_TIME 3 //time in seconds to achieve 100-0 km/h

#define RADIUS_CAR sqrt((HEIGHT_CAR / 2) * (HEIGHT_CAR / 2) + (WIDTH_CAR / 2) * (WIDTH_CAR / 2))    // Car's diagonal radius
#define PHASE atan2(HEIGHT_CAR, WIDTH_CAR)  // Angle between diagonal and width
#define K 0.2   // Proportionality constant for steering

#define LIDAR_FRONT_ANGLE 30
#define LIDAR_CENTRAL_ANGLE 10
#define SMIN 10 //minimum sensor distance (LIDAR)
#define SMAX 150    //maximum sensor distance
#define STEP 1  //sensor resolution 




void* physical_task(void *arg){
    
    //debugging
    printf("IL VALORE DEL PIXEL_WHEELS DISTANCE È %f\n", PIXEL_WHEELS_DISTANCE);
    printf("CIAO DA PHYSICAL TASK!\n");
    printf("LA PIXEL TOP SPEED È: %f\n", PIXEL_TOP_SPEED);
    printf("IL TIME STEP È: %f\n", TIME_STEP);
    printf("L'ACCELERATION TIME È: %d\n", ACCELERATION_TIME);
    printf("IL VELOCITY RATE UP È %f\n", VELOCITY_RATE_UP);
    printf("IL VELOCITY RATE DOWN È %f\n", VELOCITY_RATE_DOWN);

    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    time_add_ms(&t, PERIOD);

    int crash_control = 1;  //if 1 it is the first time we have a crash

    // Extract the car ID from the argument
    int id = *((int*)arg);
    printf("ID: %d\n", id);

    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    time_copy(&tp[id].at, now);
    time_copy(&tp[id].dl, now);

    while(1) {
        if(key[KEY_ESC]) break; // Exit the loop if the ESC key is pressed

        // Update activation time and deadline
        time_add_ms(&tp[id].at, tp[id].period);
        time_add_ms(&tp[id].dl, tp[id].deadline);

        autonomous(id);

        if((my_car[id].speed < 0.1) && (my_car[id].speed > -0.1)){ 
        my_car[id].speed = 0;
        }

        if((crash_detection(id, my_car[id].position_x, my_car[id].position_y)) && crash_control){
            my_car[id].speed = - 0.2 * my_car[id].speed  - copysign(50.0, my_car[id].speed);
            crash_control = 0;
        }

        if(!(crash_detection(id, my_car[id].position_x, my_car[id].position_y))){
            crash_control = 1;
        }

        compute_position(id);

        int dead = deadline_miss(id);
        int period = task_period(id);
        int relative_deadline = task_deadline(id);

        printf("Il periodo del task %d è %d\n", id, period);
        printf("La deadline relativa del task %d è %d\n", id, relative_deadline);
        printf("Deadline miss detected: %d\n", dead);
        printf("Il tempo di attivazione futuro in nsec è: %ld\n", tp[id].at.tv_nsec);
        printf("Il tempo di attivazione futuro in sec è: %ld\n", tp[id].at.tv_sec);
        printf("La prossima dealdine assoluta in nsec è: %ld\n", tp[id].dl.tv_nsec);
        printf("La prossima deadline assoluta in sec è: %ld\n", tp[id].dl.tv_sec);
        printf("Deadline miss detected: %d\n", dead);

        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL);
        time_add_ms(&t, PERIOD);
    }    
    return NULL;
}
              
int crash_detection(int id, int x_car, int y_car){  //takes absolute position of the id-car and returns 1 for crash detection, 0 otherwise

    int xr_back = x_car - (int) (RADIUS_CAR * sin(my_car[id].orientation * DEGREE_TO_RADIANT + PHASE));     //posterior right vertex of the rectangle shaping the car
    int yr_back = y_car - (int) (RADIUS_CAR * cos(my_car[id].orientation * DEGREE_TO_RADIANT + PHASE));
 
    int xl_back = x_car - (int) (RADIUS_CAR * sin(my_car[id].orientation * DEGREE_TO_RADIANT - PHASE));     //posterior left vertex of the rectangle shaping the car
    int yl_back = y_car - (int) (RADIUS_CAR * cos(my_car[id].orientation * DEGREE_TO_RADIANT - PHASE));

    int xl_front = x_car + (int) (RADIUS_CAR * sin(my_car[id].orientation * DEGREE_TO_RADIANT + PHASE));    //anterior left vertex of the rectangle shaping the car
    int yl_front = y_car + (int) (RADIUS_CAR * cos(my_car[id].orientation * DEGREE_TO_RADIANT + PHASE));

    int xr_front = x_car + (int) (RADIUS_CAR * sin(my_car[id].orientation * DEGREE_TO_RADIANT - PHASE));    //anterior right vertex of the rectangle shaping the car
    int yr_front = y_car + (int) (RADIUS_CAR * cos(my_car[id].orientation * DEGREE_TO_RADIANT - PHASE));

    int xm_back = (xr_back+xl_back)/2;
    int ym_back = (yr_back+yl_back)/2;

    int xm_left = (xl_back+xl_front)/2;
    int ym_left = (yl_back+yl_front)/2;

    int xm_right = (xr_back+xr_front)/2;
    int ym_right = (yr_back+yr_front)/2;

    int xm_front = (xr_front+xl_front)/2;
    int ym_front = (yr_front+yl_front)/2;

    int boolean_vertex = matrix[yr_back][xr_back] && matrix[yl_back][xl_back] && matrix[yl_front][xl_front] && matrix[yr_front][xr_front];
    int boolean_medium = matrix[ym_back][xm_back] && matrix[ym_left][xm_left] && matrix[ym_right][xm_right] && matrix[ym_front][xm_front];

    if (!(boolean_vertex && boolean_medium)) {
        return 1;
    }


    for (int k = 0; k < num_obstacles; k++) {

        int boolean_rback = (xr_back > obstacle_vector[k].x_o && xr_back < obstacle_vector[k].x_o + LENGTH_OBSTACLE/2 && yr_back > obstacle_vector[k].y_o && yr_back < obstacle_vector[k].y_o + LENGTH_OBSTACLE/2 );
        int boolean_mback = (xm_back > obstacle_vector[k].x_o && xm_back < obstacle_vector[k].x_o + LENGTH_OBSTACLE/2 && ym_back > obstacle_vector[k].y_o && ym_back < obstacle_vector[k].y_o + LENGTH_OBSTACLE/2 );
        int boolean_lback = (xl_back > obstacle_vector[k].x_o && xl_back < obstacle_vector[k].x_o + LENGTH_OBSTACLE/2 && yl_back > obstacle_vector[k].y_o && yl_back < obstacle_vector[k].y_o + LENGTH_OBSTACLE/2 );
        int boolean_mleft = (xm_left > obstacle_vector[k].x_o && xm_left < obstacle_vector[k].x_o + LENGTH_OBSTACLE/2 && ym_left > obstacle_vector[k].y_o && ym_left < obstacle_vector[k].y_o + LENGTH_OBSTACLE/2 );
        int boolean_lfront = (xl_front > obstacle_vector[k].x_o && xl_front < obstacle_vector[k].x_o + LENGTH_OBSTACLE/2 && yl_front > obstacle_vector[k].y_o && yl_front < obstacle_vector[k].y_o + LENGTH_OBSTACLE/2 );
        int boolean_mfront = (xm_front > obstacle_vector[k].x_o && xm_front < obstacle_vector[k].x_o + LENGTH_OBSTACLE/2 && ym_front > obstacle_vector[k].y_o && ym_front < obstacle_vector[k].y_o + LENGTH_OBSTACLE/2 );
        int boolean_rfront = (xr_front > obstacle_vector[k].x_o && xr_front < obstacle_vector[k].x_o + LENGTH_OBSTACLE/2 && yr_front > obstacle_vector[k].y_o && yr_front < obstacle_vector[k].y_o + LENGTH_OBSTACLE/2 );
        int boolean_mright = (xm_right > obstacle_vector[k].x_o && xm_right < obstacle_vector[k].x_o + LENGTH_OBSTACLE/2 && ym_right > obstacle_vector[k].y_o && ym_right < obstacle_vector[k].y_o + LENGTH_OBSTACLE/2 );


        if (boolean_rback || boolean_lback || boolean_lfront || boolean_rfront || boolean_mback || boolean_mleft || boolean_mright || boolean_mfront) {     
            return 1;
        }
    }

    if (is_on_other_car(id, xr_back, yr_back) || is_on_other_car(id, xl_back, yl_back) || is_on_other_car(id, xl_front, yl_front) || is_on_other_car(id, xr_front, yr_front) || is_on_other_car(id, xm_back, ym_back) || is_on_other_car(id, xm_left, ym_left) || is_on_other_car(id, xm_right, ym_right) || is_on_other_car(id, xm_front, ym_front)) {
        return 1;
    }

    return 0;
}

void init_car(int id, int x_init, int y_init){
    my_car[id].position_x = x_init;
    my_car[id].position_y = y_init;
    my_car[id].orientation = 90;
    my_car[id].speed = 0;
    my_car[id].steering_angle = 0; 
    my_car[id].steering_radius = 0; //0 to say that it is not steering at all
    my_car[id].pixel_steering_radius = 0;
    my_car[id].velocity_center_x = 0;
    my_car[id].velocity_center_y = 0;
    my_car[id].angular_velocity = 0;
}

void add_velocity(int id){
    my_car[id].speed =  my_car[id].speed + VELOCITY_RATE_UP;
    if (my_car[id].speed > PIXEL_TOP_SPEED)
        my_car[id].speed = PIXEL_TOP_SPEED;
}

void sub_velocity(int id){
    my_car[id].speed -= VELOCITY_RATE_DOWN;
    if (my_car[id].speed < -PIXEL_TOP_SPEED)
        my_car[id].speed = -PIXEL_TOP_SPEED;
}

void steer_left(int id){
    if(my_car[id].steering_angle == 0 && STEERING_VELOCITY_RATE != 0){
        my_car[id].steering_angle = MINIMUM_ACTIVATION_ANGLE;
        return;
    }
    // printf("La velocità di steering risulta essere: %f", STEERING_VELOCITY_RATE);
    my_car[id].steering_angle += STEERING_VELOCITY_RATE;
    if(my_car[id].steering_angle > MAX_STEERING_ANGLE)
        my_car[id].steering_angle = MAX_STEERING_ANGLE;
    return;
}

void steer_right(int id){
    if(my_car[id].steering_angle == 0 && STEERING_VELOCITY_RATE != 0){
        my_car[id].steering_angle = -MINIMUM_ACTIVATION_ANGLE;
        return;
    }
    //printf("La velocità di steering risulta essere: %f\n", STEERING_VELOCITY_RATE);
    my_car[id].steering_angle -= STEERING_VELOCITY_RATE;
    if(my_car[id].steering_angle < -MAX_STEERING_ANGLE)
        my_car[id].steering_angle = -MAX_STEERING_ANGLE;
}

void compute_position(int id) { //compute the new position of the car
    
    float angle_radiants = DEGREE_TO_RADIANT * my_car[id].steering_angle;   //convert to radiants the steering angle
    
    if(my_car[id].steering_angle < MINIMUM_ACTIVATION_ANGLE && my_car[id].steering_angle > -MINIMUM_ACTIVATION_ANGLE){
        my_car[id].steering_angle = 0;
    }
    
    if(my_car[id].steering_angle != 0){
        my_car[id].steering_radius = PIXEL_WHEELS_DISTANCE * (1.0 / tan(angle_radiants));
        my_car[id].angular_velocity = my_car[id].speed / my_car[id].steering_radius;
        my_car[id].orientation += (my_car[id].angular_velocity * TIME_STEP) / DEGREE_TO_RADIANT;
        my_car[id].orientation = fmod(my_car[id].orientation, 360);
    }
    
    my_car[id].position_x += (my_car[id].speed * sin(my_car[id].orientation * DEGREE_TO_RADIANT) * TIME_STEP);
    my_car[id].position_y += (my_car[id].speed * cos(my_car[id].orientation * DEGREE_TO_RADIANT) * TIME_STEP);
}

int read_sensor(int x0, int y0, float alpha, int id){   
    
    //return the distance of the first pixel != BKG found from (x,y) along direction alpha

    int c = 0;
    int x, y;
    int d = SMIN;
    int appoggio = LENGTH_OBSTACLE/2;

    do{
        x = x0 + d*cos(alpha);
        y = y0 - d*sin(alpha);
        for(int i = 0; i < num_obstacles; i++){ //check if we have an obstacle in the range
            if ((x >= obstacle_vector[i].x_o) && (x <= obstacle_vector[i].x_o + appoggio) && (y >= obstacle_vector[i].y_o) && (y <= obstacle_vector[i].y_o + appoggio)){
                c = 1;
                return d;
            }           
        }

        if (is_on_other_car(id, x, y))
        {
            c = 1;
            return d;
        }
        
        c = matrix[y][x];
        d = d + STEP; 
    }   while ((d <= SMAX) && (c == 1));
   
    return d;

}

void autonomous (int id){

    // The autonomous function uses sensor readings to control the car's movement.
    // It adjusts the car's velocity and steering angle based on distances detected by sensors.


    //positions of the car where to mount sensors

    int sensor_left_x = my_car[id].position_x + (int) (RADIUS_CAR * sin(my_car[id].orientation * DEGREE_TO_RADIANT + PHASE));
    int sensor_left_y = my_car[id].position_y + (int) (RADIUS_CAR * cos(my_car[id].orientation * DEGREE_TO_RADIANT + PHASE));

    int sensor_rigth_x = my_car[id].position_x + (int) (RADIUS_CAR * sin(my_car[id].orientation * DEGREE_TO_RADIANT - PHASE));
    int sensor_rigth_y = my_car[id].position_y + (int) (RADIUS_CAR * cos(my_car[id].orientation * DEGREE_TO_RADIANT - PHASE));

    int sensor_central_x = (sensor_left_x + sensor_rigth_x)/2;
    int sensor_central_y = (sensor_left_y + sensor_rigth_y)/2;

    float alphal = (my_car[id].orientation - 90 + LIDAR_FRONT_ANGLE) * DEGREE_TO_RADIANT;
    float alphar = (my_car[id].orientation - 90 - LIDAR_FRONT_ANGLE) * DEGREE_TO_RADIANT;
    float alphac = (my_car[id].orientation - 90) * DEGREE_TO_RADIANT; 
    float alphacl = (my_car[id].orientation - 90 + LIDAR_CENTRAL_ANGLE) * DEGREE_TO_RADIANT;
    float alphacr = (my_car[id].orientation - 90 - LIDAR_CENTRAL_ANGLE) * DEGREE_TO_RADIANT;
    float alphar_lateral = (my_car[id].orientation - 180) * DEGREE_TO_RADIANT; 
    float alphal_lateral = (my_car[id].orientation) * DEGREE_TO_RADIANT; 
    
    int dl = read_sensor(sensor_left_x,sensor_left_y, alphal, id);
    int dr = read_sensor(sensor_rigth_x,sensor_rigth_y, alphar, id);
    int dc = read_sensor(sensor_central_x,sensor_central_y, alphac, id );
    int dcl = read_sensor(sensor_central_x,sensor_central_y, alphacl, id);
    int dcr = read_sensor(sensor_central_x,sensor_central_y, alphacr, id);

    // acceleration
    if (dc > SMAX){
        add_velocity(id);
    }

    // Break
    if (dc < SMAX/5){
        sub_velocity(id);
    }

    // Steering
    if (MIN(dcl,dcr) < MIN(dl,dr))
    {   
            my_car[id].steering_angle = K * atan(dcl-dcr)/DEGREE_TO_RADIANT;
    }
    else{
            my_car[id].steering_angle = K * atan(dl-dr)/DEGREE_TO_RADIANT;
    }
}

int signum(int x) {
    return (x > 0) - (x < 0);
}

void* physical_task_manual(void *arg){ 

    //manual control function
    
    //debugging
    printf("IL VALORE DEL PIXEL_WHEELS DISTANCE È %f\n", PIXEL_WHEELS_DISTANCE);
    printf("CIAO DA PHYSICAL TASK!\n");
    printf("LA PIXEL TOP SPEED È: %f\n", PIXEL_TOP_SPEED);
    printf("IL TIME STEP È: %f\n", TIME_STEP);
    printf("L'ACCELERATION TIME È: %d\n", ACCELERATION_TIME);
    printf("IL VELOCITY RATE UP È %f\n", VELOCITY_RATE_UP);
    printf("IL VELOCITY RATE DOWN È %f\n", VELOCITY_RATE_DOWN);
    //

    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    time_add_ms(&t, PERIOD);

    int crash_control = 1;  //if 1 it is the first time we have a crash

    int id = *(int*)arg; 
    printf("ID: %d\n", id);

    while(1) {
        if(key[KEY_ESC]) break;

        int key_pressed = 0;    //equal to 1 if one key wasd is pressed
        if(key[KEY_ESC]) break;
        if(key[KEY_W]){
            add_velocity(0);
            key_pressed = 1;
            printf("w\n");
        }
        if(key[KEY_S]){
            sub_velocity(0);
            key_pressed = 1;
            printf("s\n");
        }
        if(key[KEY_A]){
            steer_left(0);
            key_pressed = 1;
            printf("a\n");
            printf("My steering angle is %f\n", my_car[0].steering_angle);
        }
        if(key[KEY_D]){
            steer_right(0);
            key_pressed = 1;
            printf("d\n");
            printf("My steering angle is %f\n", my_car[0].steering_angle);
        } 
        if((!key[KEY_W]) && (!key[KEY_S])) {
            my_car[0].speed *= DUMPING_FACTOR_VELOCITY;  //if no command is given from keyboard add friction
        }
        if((!key[KEY_A]) && (!key[KEY_D])) {
            my_car[0].steering_angle *= DUMPING_FACTOR_STEERING;  //if no command is given from keyboard add friction
        }

        if((my_car[id].speed < 0.5) && (my_car[id].speed > -0.5)){ 
        my_car[id].speed = 0;
        }

        if((crash_detection(id, my_car[id].position_x, my_car[id].position_y)) && crash_control){
            my_car[id].speed = - copysign(50.0, my_car[id].speed); //- DUMPA_MAX_VELOCITY * my_car[id].speed 
            crash_control = 0;
        }

        if(!(crash_detection(id, my_car[id].position_x, my_car[id].position_y))){
            crash_control = 1;
        }

        compute_position(id);

        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL);
        time_add_ms(&t, PERIOD);
    }    
    return NULL;
}

int is_on_other_car(int id, int x, int y){

    /**
     * Checks if the specified point (x, y) is on another car, given the id of the current car.
     * return 1 if the point is on another car, 0 otherwise.
     */

    for (int i = 0; i < MAX_CAR; i++){
        if (i != id){

            int dx = x - my_car[i].position_x;
            int dy = y - my_car[i].position_y;
            int distance = sqrt(dx * dx + dy * dy);
            float angle = atan2(dy, dx);
            angle = (90-my_car[i].orientation) * DEGREE_TO_RADIANT - angle;

            int dx_rotate = distance * cos(angle);
            int dy_rotate = distance * sin(angle);

            if (dx_rotate > -WIDTH_CAR/2 && dx_rotate < WIDTH_CAR/2 && dy_rotate > -HEIGHT_CAR/2 && dy_rotate < HEIGHT_CAR/2){
                return 1;
            }
        }
    }

    return 0;
}

