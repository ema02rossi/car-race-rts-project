//libreria ptask.c

#include <pthread.h>
#include <time.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>
#include "ptask.h"
#include "globals.h"



extern struct timespec ptask_t0;  // system start time

extern int ptask_policy; // scheduler





void time_copy(struct timespec *td, struct timespec ts){

    td->tv_sec = ts.tv_sec;
    td->tv_nsec = ts.tv_nsec;

}

void time_add_ms(struct timespec *t, int ms){
    t->tv_sec += ms/1000;
    t->tv_nsec += (ms%1000)*1000000;
    if (t->tv_nsec > 1000000000) {
        t->tv_nsec -= 1000000000;
        t->tv_sec += 1;
        }
}

int time_cmp(struct timespec t1, struct timespec t2){
    if (t1.tv_sec > t2.tv_sec) return 1;
    if (t1.tv_sec < t2.tv_sec) return -1;
    if (t1.tv_nsec > t2.tv_nsec) return 1;
    if (t1.tv_nsec < t2.tv_nsec) return -1;
    return 0;
}



void ptask_init(int policy){ //initialize the task with a specific policy

    ptask_policy = policy;
    clock_gettime(CLOCK_MONOTONIC, &ptask_t0);
    // initialize activation semaphores
    for (int i = 0; i < MAX_TASKS; i++)
    sem_init(&tp[i].tsem, 0, 0);

}

long get_systime (int unit){ //return the time elapsed after the global parameter ptask_t0

    struct timespec t; 
    long tu, mul, div;
    
    switch (unit){
        case MICRO: mul = 1000000; div = 1000; break;

        case MILLI: mul = 1000; div = 1000000; break;

        default: mul = 1000; div = 1000000; break;
    }

    clock_gettime(CLOCK_MONOTONIC, &t);
    tu = (t.tv_sec - ptask_t0.tv_sec)*mul;
    tu += (t.tv_nsec - ptask_t0.tv_nsec)/div;

    return tu;

}

void task_activate(int id){ 
    sem_post(&tp[id].tsem);
}

int task_create(int id, void* (*task)(void *), int period, int drel, int prio, int aflag){ 
    
    pthread_attr_t myatt;
    struct sched_param mypar;
    int tret;

    if (id >= MAX_TASKS) return -1;

    tp[id].arg = id;
    tp[id].period = period;
    tp[id].deadline = drel;
    tp[id].priority = prio;
    tp[id].dmiss = 0;

    pthread_attr_init(&myatt);
    pthread_attr_setinheritsched(&myatt,PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&myatt, ptask_policy);
    mypar.sched_priority = tp[id].priority;
    pthread_attr_setschedparam(&myatt, &mypar);
    tret = pthread_create(&tp[id].tid, &myatt, task, (void*)(&tp[id]));
    if (aflag == ACT) task_activate(id);
    if (tret != 0){
        printf("Error creating thread: %s", strerror(tret));  //print the error message if something goes wrong (use sudo)
    }
    return tret;
    }




void wait_for_task_end(int id){
    pthread_join(tp[id].tid, NULL);
}

void wait_for_activation(int id){ //wait untill the task id starts to be launched again
    struct timespec t;
    sem_wait(&tp[id].tsem);
    clock_gettime(CLOCK_MONOTONIC, &t);
    time_copy(&(tp[id].at), t);
    time_copy(&(tp[id].dl), t);
    time_add_ms(&(tp[id].at), tp[id].period);
    time_add_ms(&(tp[id].dl), tp[id].deadline);
}


int get_task_index(void* arg){

    struct task_par *tpar;
    tpar = (struct task_par *)arg;
    return tpar->arg;

}

int deadline_miss(int id){ //increment of one the number of deadline miss and send a warning
    
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (time_cmp(now, tp[id].dl) > 0) {
        tp[id].dmiss++;
        return 1;
        }
    return 0;

}

void wait_for_period(int id){

    clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &(tp[id].at), NULL);
    time_add_ms(&(tp[id].at), tp[id].period);
    time_add_ms(&(tp[id].dl), tp[id].period);

    }

void task_setperiod(int id,int period){
        tp[id].period = period;
    }

void task_setdeadline(int id, int deadline){

    tp[id].deadline = deadline;
}

int task_period(int id){

    return tp[id].period;

}

int task_deadline(int id){

    return tp[id].deadline;

}

void task_atime(int id, struct timespec* at){ // store in at the next activation time

    at->tv_sec = tp[id].at.tv_sec;
    at->tv_nsec = tp[id].at.tv_nsec;

}

void task_adline(int id, struct timespec* dl){ // store in dl the next absolute deadline

    dl->tv_sec = tp[id].dl.tv_sec;
    dl->tv_nsec = tp[id].dl.tv_nsec;

}

