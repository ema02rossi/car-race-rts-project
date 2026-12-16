/*------------------------------------------------------------------------------
main.c
------------------------------------------------------------------------------*/


#include <allegro.h>
#include "ptask.h"
#include <stdio.h>
#include <semaphore.h>
#include "graphic.h"
#include "physical.h"
#include "globals.h"

#define ACT 1
#define NO_ACT 2

struct timespec ptask_t0;  // system start time

int ptask_policy = SCHED_FIFO; // scheduler

//GRAPHIC TASK
#define PER1 (PERIOD) // task period in ms
#define DREL1 (PERIOD) // relative deadline in ms
#define PRIO1 20 // task priority

//PHYSICAL TASK
#define PER2 (PERIOD) // task period in ms
#define DREL2 (PERIOD) // relative deadline in ms
#define PRIO2 20 // task priority

void Initialize_matrix(const char *filename)
{
    // Inizializzazione
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        perror("Errore nell'apertura del file");
        return;
    }

    // Leggi la matrice dal file
    for (int i = 0; i < HEIGHT; i++)
    {
        for (int j = 0; j < WIDTH; j++)
        {
            // Controllo del ritorno di fscanf

            int ret = fscanf(file, "%d", &matrix[i][j]);
            if (ret != 1)
            {
                // Se fscanf non ha letto un intero correttamente, stampa un messaggio d'errore
                printf("Errore nella lettura del file: %d\n", ret); // Mostra il valore di ritorno
                fclose(file);
                return;
            }
        }
    }

    fclose(file);
    return;
}

int main(){

    // Take initial system time

    clock_gettime(CLOCK_MONOTONIC, &ptask_t0);

    //Initizialization
    Initialize_matrix("autodromo_cordolato.txt");   // insert the chosen track
    num_obstacles = 0;

    //Starting Allegro

    allegro_init();
    install_keyboard();
    install_mouse();
    set_color_depth(8);
    set_gfx_mode(GFX_AUTODETECT_WINDOWED,W,H,0,0);  // windowed: in fullscreen Allegro grabs the keyboard and under Wayland keys never arrive
    
    int manual = 1; // if 1 the first car can be controlled by the user

    for (int i = 0; i < MAX_CAR; i++){
        init_car(i, 2300 + i * 100, 900 + (150 * (i % 2) - 100));
    }

    if (manual){    
    task_create(0, physical_task_manual, PER1, DREL1, PRIO1, ACT);
    }
        
    for (int i = manual; i < MAX_CAR; i++) {
        task_create(i, physical_task, PER1, DREL1, PRIO1, ACT);
        printf("MAIN: task%d created\n", i);
    }
    
    task_create(MAX_CAR, graphic_task, PER2, DREL2, PRIO2, ACT);
    printf("MAIN: physical task created\n");

    for(int i = 0; i < MAX_CAR +1; i++){
        wait_for_task_end(i);
    }

    //Closing Allegro
    allegro_exit();

    for(int i = 0; i < MAX_CAR +1; i++){
        printf("Il numero di deadline miss per il task %d è: %d\n", i, tp[i].dmiss);
    }
    printf("Il numero totale di cicli è: %ld", num_cycles);

    return 0;
}