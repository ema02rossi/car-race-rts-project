//header file della libreria ptask.h

#include <pthread.h>
#include <time.h>

#define MICRO 1
#define MILLI 2

#define ACT 1
#define NO_ACT 2

#define CLOCK_MONOTONIC 1
#define TIMER_ABSTIME 1


void ptask_init(int policy);
long get_systime (int unit);
int task_create(int id, void* (*task)(void *), int period, int drel, int prio, int aflag);
void task_activate(int id);
void wait_for_task_end(int id);
void wait_for_activation(int id);
int get_task_index(void* arg);
int deadline_miss(int id);
void wait_for_period(int id);
void task_setperiod(int id,int period);
void task_setdeadline(int id, int deadline);
int task_period(int id);
int task_deadline(int id);
void task_atime(int id, struct timespec* at);
void task_adline(int id, struct timespec* dl);
void time_copy(struct timespec *td, struct timespec ts);
void time_add_ms(struct timespec *t, int ms);
int time_cmp(struct timespec t1, struct timespec t2);