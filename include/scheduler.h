#ifndef SCHEDULER_H
#define SCHEDULER_H

#define MAX_PROCS 256
#define MAX_TIMELINE 10000

typedef struct {
    int pid;
    int arrival_time;
    int burst_time;
    int priority;
    int remaining_time;
    int start_time;      // -1 if not started yet
    int completion_time; // -1 if not completed
    int turnaround_time;
    int waiting_time;
    int response_time;
} process_t;

typedef struct {
    int time;    // start time
    int pid;     // pid or -1 for idle
    int duration;
} timeline_event_t;

typedef struct {
    double avg_turnaround_time;
    double avg_waiting_time;
    double avg_response_time;
    double cpu_utilization;
    double throughput;
    double fairness_index;
} metrics_t;

/* Algorithms (fill timeline, return total_time) */
int schedule_fifo(process_t processes[], int n, timeline_event_t timeline[]);
int schedule_sjf(process_t processes[], int n, timeline_event_t timeline[]);
int schedule_stcf(process_t processes[], int n, timeline_event_t timeline[]);
int schedule_rr(process_t processes[], int n, int quantum, timeline_event_t timeline[]);
int schedule_mlfq(process_t processes[], int n, int num_queues, int quantums[], int boost_interval, timeline_event_t timeline[]);

/* metrics */
void calculate_metrics(process_t processes[], int n, int total_time, timeline_event_t timeline[], int timeline_len, metrics_t *m);

/* helpers */
void copy_processes(process_t dst[], process_t src[], int n);

#endif
