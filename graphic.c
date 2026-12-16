#include <allegro.h> 
#include <stdio.h>
#include <semaphore.h>
#include <math.h>
#include "ptask.h"
#include "graphic.h"
#include "globals.h"

BITMAP *my_focus;
# define M_PI		3.14159265358979323846	/* pi */
#define DEGREE_TO_RADIANT (M_PI / 180)


int grey = 7;   // useful colors for the track
int brown = 6;
int red = 12;
int white = 15;
int green = 10;
long int num_cycles = 0; //number of total cycles of execution of the periodic tasks

float scale = 0.1;  //for rotate_scaled_sprite

int id_focus = 0;   //variable to decide the focus


void* graphic_task(void* arg) {
   
    my_focus = create_bitmap(W, H);

    char *filenames[MAX_CAR];   //vetor of strings containing the names of all 
    for (int i = 0; i < MAX_CAR; i++) {
        switch (i % 5) {
            case 0: filenames[i] = "red_car.bmp"; break;
            case 1: filenames[i] = "yellow_car.bmp"; break;
            case 2: filenames[i] = "green_car.bmp"; break;
            case 3: filenames[i] = "grey_car.bmp"; break;
            case 4: filenames[i] = "formula1_car.bmp"; break;
        }
    }
    

    char obstacle_file[] = "obstacle.bmp";

    BITMAP *sprite_macchinine [MAX_CAR];
    for (int i = 0; i < MAX_CAR; i++) {
        sprite_macchinine[i] = load_bitmap(filenames[i], NULL);
    }
    BITMAP *obstacle_bitmap = load_bitmap(obstacle_file, NULL);

    for (int i = 0; i < MAX_CAR; i++) {
        if (sprite_macchinine[i] == NULL) {    //to check that everything is ok
            printf("Problema nel fare il loading della sprite %d\n", i);
            return NULL;
        }
    }

    if (obstacle_bitmap == NULL){   //to check that everything is ok
        printf("Problema nel fare il loading di obstacle\n");
        return NULL;
    }

    for (int k = 0; k < MAX_CAR; k++) {
        for (int i = 0; i < sprite_macchinine[k]->w; i++) {    //to make background transparent in order to use draw_sprite
            for (int j = 0; j < sprite_macchinine[k]->h; j++) {
                if (getpixel(sprite_macchinine[k], i, j) == 15)
                    putpixel(sprite_macchinine[k], i, j, 0);
            }
        }
    }
    
    struct timespec t; //memorizes the time status of the graphic task 
    
    int count = 0;  //to avoid obstacle_vector saturation just with one click

    clock_gettime(CLOCK_MONOTONIC, &t);
    time_add_ms(&t, PERIOD);
    int car_focus = 0; //numero della macchinina su cui è posizionato il focus
    int guard = 1;


    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    time_copy(&tp[MAX_CAR].at, now);
    time_copy(&tp[MAX_CAR].dl, now);

    do {

        time_add_ms(&tp[MAX_CAR].at, tp[MAX_CAR].period);
        time_add_ms(&tp[MAX_CAR].dl, tp[MAX_CAR].deadline);


        // Handle keyboard input to switch car focus and update display
        if(key[KEY_ENTER] && guard){
            car_focus = (car_focus + 1) % MAX_CAR;
            switch_focus(car_focus);
            guard = 0;
        }
        if(key[KEY_BACKSPACE] && guard){
            car_focus = (((car_focus - 1) % MAX_CAR) + MAX_CAR) % MAX_CAR;
            switch_focus(car_focus);
            guard = 0;
        }
        if(!key[KEY_BACKSPACE] && !key[KEY_ENTER] && !guard)
            guard = 1;
        focus(my_car[id_focus].position_x, my_car[id_focus].position_y);
        

        float angles[MAX_CAR];

        for (int i = 0; i < MAX_CAR; i++) {
            angles[i] = 64 - (128/180.0) * my_car[i].orientation; //angle in [0, 256]
            if (i == id_focus){
                rotate_scaled_sprite(my_focus,sprite_macchinine[i], (W-WIDTH_CAR)/2, (H-HEIGHT_CAR)/2, ftofix(angles[i]), ftofix(scale));
            }
            else if (check_car_compatibility(i))
            {
                int diff_x = my_car[i].position_x - my_car[id_focus].position_x;
                int diff_y = my_car[i].position_y - my_car[id_focus].position_y;

                rotate_scaled_sprite(my_focus,sprite_macchinine[i], (W-WIDTH_CAR)/2 + diff_x , (H-HEIGHT_CAR)/2 + diff_y, ftofix(angles[i]), ftofix(scale));
            }
            
        }
        
        //draw_border(id_focus, my_car[id_focus].position_x, my_car[id_focus].position_y);  // Draw the critical points on the car's perimeter

        draw_obstacles(obstacle_bitmap, my_car[id_focus].position_x, my_car[id_focus].position_y);

        blit(my_focus, screen, 0, 0, 0, 0, my_focus->w, my_focus->h);

        show_mouse(screen);
        if (mouse_b == 1 && count == 0){   //if mouse is pressed add the obstacle position to the obstacle list and draw obstacles
            int x = my_car[id_focus].position_x - W/2 + mouse_x; //to get absolute coordinates referred to the center of the track
            int y = my_car[id_focus].position_y - H/2 + mouse_y;
            if(check_obstacle_compatibility(my_car[id_focus].position_x, my_car[id_focus].position_y)){
                obstacle_add(x, y);
            }
            count++;
        }
        if(mouse_b == 0 && count != 0) count = 0;
        
        int dead = deadline_miss(MAX_CAR);
        int period = task_period(MAX_CAR);
        int relative_deadline = task_deadline(MAX_CAR);

        printf("Il periodo del task grafico è %d\n", period);
        printf("La deadline relativa del task grafico  è %d\n", relative_deadline);
        printf("Deadline miss detected: %d\n", dead);
        printf("Il tempo di attivazione futuro in nsec è: %ld\n", tp[MAX_CAR].at.tv_nsec);
        printf("Il tempo di attivazione futuro in sec è: %ld\n", tp[MAX_CAR].at.tv_sec);
        printf("La prossima dealdine assoluta in nsec è: %ld\n", tp[MAX_CAR].dl.tv_nsec);
        printf("La prossima deadline assoluta in sec è: %ld\n", tp[MAX_CAR].dl.tv_sec);
        printf("Deadline miss detected: %d\n", dead);

        num_cycles++;  
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL);
        time_add_ms(&t, PERIOD);

    }

    while (!key[KEY_ESC]);

    return NULL;

}

void draw_border(int id, int x_car, int y_car){  
    
    //draw the vertex of the rectangle shaping the car

    float radius_car = sqrt((HEIGHT_CAR / 2) * (HEIGHT_CAR / 2) + (WIDTH_CAR / 2) * (WIDTH_CAR / 2));

    float phase = atan2(HEIGHT_CAR, WIDTH_CAR);

    int xr_back = x_car - (int) (radius_car * sin(my_car[id].orientation * DEGREE_TO_RADIANT + phase));     //posterior right vertex of the rectangle shaping the car
    int yr_back = y_car - (int) (radius_car * cos(my_car[id].orientation * DEGREE_TO_RADIANT + phase));
 
    int xl_back = x_car - (int) (radius_car * sin(my_car[id].orientation * DEGREE_TO_RADIANT - phase));     //posterior left vertex of the rectangle shaping the car
    int yl_back = y_car - (int) (radius_car * cos(my_car[id].orientation * DEGREE_TO_RADIANT - phase));

    int xl_front = x_car + (int) (radius_car * sin(my_car[id].orientation * DEGREE_TO_RADIANT + phase));    //anterior left vertex of the rectangle shaping the car
    int yl_front = y_car + (int) (radius_car * cos(my_car[id].orientation * DEGREE_TO_RADIANT + phase));

    int xr_front = x_car + (int) (radius_car * sin(my_car[id].orientation * DEGREE_TO_RADIANT - phase));    //anterior right vertex of the rectangle shaping the car
    int yr_front = y_car + (int) (radius_car * cos(my_car[id].orientation * DEGREE_TO_RADIANT - phase));

    int xm_back = (xr_back+xl_back)/2;
    int ym_back = (yr_back+yl_back)/2;

    int xm_left = (xl_back+xl_front)/2;
    int ym_left = (yl_back+yl_front)/2;

    int xm_right = (xr_back+xr_front)/2;
    int ym_right = (yr_back+yr_front)/2;

    int xm_front = (xr_front+xl_front)/2;
    int ym_front = (yr_front+yl_front)/2;

    putpixel(my_focus, W/2 + xr_back - my_car[0].position_x, H/2 + yr_back - my_car[0].position_y , red);
    putpixel(my_focus, W/2 + xl_back - my_car[0].position_x, H/2 + yl_back - my_car[0].position_y , red);
    putpixel(my_focus, W/2 + xl_front - my_car[0].position_x, H/2 + yl_front - my_car[0].position_y , red);
    putpixel(my_focus, W/2 + xr_front - my_car[0].position_x, H/2 + yr_front - my_car[0].position_y , red);

    putpixel(my_focus, W/2 + xm_back - my_car[0].position_x, H/2 + ym_back - my_car[0].position_y , red);
    putpixel(my_focus, W/2 + xm_left - my_car[0].position_x, H/2 + ym_left - my_car[0].position_y , red);
    putpixel(my_focus, W/2 + xm_right - my_car[0].position_x, H/2 + ym_right - my_car[0].position_y , red);
    putpixel(my_focus, W/2 + xm_front - my_car[0].position_x, H/2 + ym_front - my_car[0].position_y , red);
}

int check_obstacle_compatibility(int x_f, int y_f){ 

    //check if the obstacle overlaps with the street border, the car or if it is outside the track

    int appoggio = LENGTH_OBSTACLE/2;
    for (int i = 0; i < appoggio; i++){ 
        for (int j = 0; j < appoggio; j++){
            if(!(matrix[y_f - H/2 + mouse_y + j][x_f - W/2 + mouse_x + i]) || (getpixel(my_focus, mouse_x + i, mouse_y + j) != grey)){
                return 0;
            }
        }     
    }
    return 1;
}

void obstacle_add(int x, int y){
    if(num_obstacles >= MAX_NUM_OBSTACLES) return;
    struct obstacle new_element;
    new_element.x_o = x;
    new_element.y_o = y;
    num_obstacles++;
    new_element.list_position = num_obstacles;
    obstacle_vector[num_obstacles -1] = new_element;
    printf("ostacolo creato\n");
}

void focus(int x_f, int y_f){

    // modify myfocus BITMAP based on the center position

    if (x_f > WIDTH - (W)/2) {
        x_f = WIDTH - (W)/2;
    }
    if (y_f > HEIGHT - (H)/2) {
        y_f = HEIGHT - (H)/2;
    }

    if (x_f < (W)/2) {
        x_f = (W)/2;
    }
    if (y_f < (H)/2) {
        y_f = (H)/2;
    }

    for (int j = 0; j < H; j++){
        for(int i = 0; i < W; i++){
            int xt = (i + x_f - (W)/2);
            int yt = (j + y_f - (H)/2);
            if(matrix[yt][xt] == 0){ 
                putpixel(my_focus, i, j, brown);
            }
            else if (matrix[yt][xt] == 1){
                putpixel(my_focus, i, j, grey);
            }
            else if (matrix[yt][xt] == 2)
            {
                putpixel(my_focus, i, j, red);
            }
            else if (matrix[yt][xt] == 3)
            {
                putpixel(my_focus, i, j, white);
            }
            else if (matrix[yt][xt] == 4)
            {
                putpixel(my_focus, i, j, green);
            }
            
                 
        }
    }
}

void draw_obstacles(BITMAP *obstacle_bpm, int x_f, int y_f){  
    
    //take focus x_f and y_f and draw the obstacles that are within the focus
    
    int x, y;
    for(int i = 0; i < num_obstacles; i++){
        x = obstacle_vector[i].x_o;
        y = obstacle_vector[i].y_o;
        if((x - x_f) <= -W/2 || (x -x_f) >= W/2 || (y -y_f) < -H/2 || (y - y_f) >= H/2) continue; //the obstacle is not inside the focus (succedono cose strane ai bordi, da aggiustare)
        stretch_sprite(my_focus, obstacle_bpm, x - x_f + W/2 , y - y_f + H/2, LENGTH_OBSTACLE/2, LENGTH_OBSTACLE/2);
    }
    
}

int check_car_compatibility(int id){
    int x1_check = my_car[id_focus].position_x - W/2;
    int x2_check = my_car[id_focus].position_x + W/2;
    int y1_check = my_car[id_focus].position_y - H/2;
    int y2_check = my_car[id_focus].position_y + H/2;

    if ((x1_check < my_car[id].position_x && x2_check > my_car[id].position_x) && (y1_check < my_car[id].position_y && y2_check > my_car[id].position_y))
    {
        return 1;
    }

    return 0;
}

void switch_focus (int id){ //to switch car
    id_focus = id;
}