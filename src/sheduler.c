#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scheduler.h"

/* prototypes of algorithms */
int schedule_fifo(process_t processes[], int n, timeline_event_t timeline[]);
int schedule_sjf(process_t processes[], int n, timeline_event_t timeline[]);
int schedule_stcf(process_t processes[], int n, timeline_event_t timeline[]);
int schedule_rr(process_t processes[], int n, int quantum, timeline_event_t timeline[]);
int schedule_mlfq(process_t processes[], int n, int num_queues, int quantums[], int boost_interval, timeline_event_t timeline[]);
void calculate_metrics(process_t processes[], int n, int total_time, timeline_event_t timeline[], int timeline_len, metrics_t *m);

void print_help() {
    printf("Usage: scheduler <workload-file> <algorithm> [params]\n");
    printf("Algorithms:\n");
    printf("  fifo\n");
    printf("  sjf\n");
    printf("  stcf\n");
    printf("  rr <quantum>\n");
    printf("  mlfq <num_queues> <q0> <q1> ... <boost_interval>\n");
}

/* load workload file format: lines of 'arrival burst priority' optionally pid omitted */
int load_workload(const char *fname, process_t procs[]) {
    FILE *f = fopen(fname, "r");
    if (!f) { perror("open workload"); return -1; }
    int pid=1;
    int arrival, burst, priority;
    int count=0;
    while (fscanf(f, "%d %d %d", &arrival, &burst, &priority) == 3) {
        procs[count].pid = pid++;
        procs[count].arrival_time = arrival;
        procs[count].burst_time = burst;
        procs[count].priority = priority;
        procs[count].remaining_time = burst;
        procs[count].start_time = -1;
        procs[count].completion_time = -1;
        count++;
        if (count >= MAX_PROCS) break;
    }
    fclose(f);
    return count;
}

void print_timeline(timeline_event_t timeline[], int tlen) {
    printf("\nGantt Timeline (events):\n");
    for (int i=0;i<tlen;i++) {
        if (timeline[i].pid == -1) {
            printf("[%4d - %4d] IDLE\n", timeline[i].time, timeline[i].time + timeline[i].duration);
        } else {
            printf("[%4d - %4d] P%d\n", timeline[i].time, timeline[i].time + timeline[i].duration, timeline[i].pid);
        }
    }
    // condensed bar (time scale)
    printf("\nGantt Chart:\n");
    // compute total end time
    int end = 0;
    for (int i=0;i<tlen;i++) end = timeline[i].time + timeline[i].duration;
    // print timeline line
    for (int i=0;i<tlen;i++) {
        for (int x=0;x<timeline[i].duration; x++) {
            if (timeline[i].pid == -1) putchar('.');
            else {
                // map pid to char
                int c = (timeline[i].pid % 10);
                putchar('0' + c);
            }
        }
    }
    printf("\nTime scale: 0");
    int cur=0;
    for (int i=0;i<tlen;i++) {
        cur += timeline[i].duration;
        if (cur % 5 == 0) printf(" %d", cur);
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    if (argc < 3) { print_help(); return 1; }
    const char *workload = argv[1];
    const char *alg = argv[2];

    process_t procs[MAX_PROCS];
    int n = load_workload(workload, procs);
    if (n <= 0) { fprintf(stderr, "No processes loaded.\n"); return 1; }

    timeline_event_t timeline[MAX_TIMELINE];
    int tlen = 0;
    int total_time = 0;

    if (strcmp(alg, "fifo")==0) {
        total_time = schedule_fifo(procs, n, timeline);
        // need to recompute timeline length: schedule functions return end time only; we will reconstruct tlen by iterating until end
        // but our implementations returned integer t (end time). We'll compute tlen by scanning timeline array until an empty slot.
    } else if (strcmp(alg, "sjf")==0) {
        total_time = schedule_sjf(procs, n, timeline);
    } else if (strcmp(alg, "stcf")==0) {
        total_time = schedule_stcf(procs, n, timeline);
    } else if (strcmp(alg, "rr")==0) {
        if (argc < 4) { fprintf(stderr, "rr requires quantum\n"); return 1; }
        int q = atoi(argv[3]);
        total_time = schedule_rr(procs, n, q, timeline);
    } else if (strcmp(alg, "mlfq")==0) {
        if (argc < 5) { fprintf(stderr, "mlfq requires num_queues and quantums...\n"); return 1; }
        int numq = atoi(argv[3]);
        if (numq < 1 || numq > 16) { fprintf(stderr, "num_queues 1..16\n"); return 1; }
        int quantums[16];
        int idx = 0;
        for (int i=0;i<numq;i++) quantums[i] = atoi(argv[4 + i]);
        int boost = atoi(argv[4 + numq]);
        total_time = schedule_mlfq(procs, n, numq, quantums, boost, timeline);
    } else {
        fprintf(stderr, "Unknown algorithm %s\n", alg); return 1;
    }

    // determine timeline length
    int tcount = 0;
    for (int i=0;i<MAX_TIMELINE;i++) {
        if (timeline[i].duration == 0 && i>0) break;
        if (timeline[i].duration>0) tcount++;
    }

    // if schedule functions didn't set per-process completion/start info in original array,
    // the implementations set values inside their local copies. To keep it simple for metrics,
    // we will recompute per-process times by scanning timeline events:
    for (int i=0;i<n;i++) {
        procs[i].start_time = -1;
        procs[i].completion_time = -1;
        procs[i].remaining_time = procs[i].burst_time;
    }
    for (int i=0;i<tcount;i++) {
        int pid = timeline[i].pid;
        if (pid == -1) continue;
        // find process index by pid
        int idx = -1;
        for (int j=0;j<n;j++) if (procs[j].pid == pid) { idx=j; break; }
        if (idx==-1) continue;
        if (procs[idx].start_time == -1) procs[idx].start_time = timeline[i].time;
        procs[idx].remaining_time -= timeline[i].duration;
        if (procs[idx].remaining_time <= 0) {
            procs[idx].completion_time = timeline[i].time + timeline[i].duration;
            procs[idx].turnaround_time = procs[idx].completion_time - procs[idx].arrival_time;
            procs[idx].waiting_time = procs[idx].turnaround_time - procs[idx].burst_time;
            procs[idx].response_time = procs[idx].start_time - procs[idx].arrival_time;
        }
    }
    // if some completion_time not set (shouldn't), set to last time
    int lastt = 0;
    for (int i=0;i<tcount;i++) lastt = timeline[i].time + timeline[i].duration;
    for (int i=0;i<n;i++) if (procs[i].completion_time == -1) procs[i].completion_time = lastt;

    metrics_t m;
    calculate_metrics(procs, n, lastt, timeline, tcount, &m);

    // print processes table
    printf("\nProcesses:\n");
    printf("PID\tArrival\tBurst\tStart\tCompletion\tTurnaround\tWaiting\tResponse\n");
    for (int i=0;i<n;i++) {
        printf("%d\t%d\t%d\t%d\t%d\t\t%d\t\t%d\t%d\n",
            procs[i].pid, procs[i].arrival_time, procs[i].burst_time,
            procs[i].start_time, procs[i].completion_time,
            procs[i].turnaround_time, procs[i].waiting_time, procs[i].response_time);
    }
    print_timeline(timeline, tcount);

    printf("\nMetrics:\n");
    printf("Avg Turnaround Time: %.2f\n", m.avg_turnaround_time);
    printf("Avg Waiting Time:    %.2f\n", m.avg_waiting_time);
    printf("Avg Response Time:   %.2f\n", m.avg_response_time);
    printf("CPU Utilization:     %.2f%%\n", m.cpu_utilization);
    printf("Throughput:          %.4f proc/unit\n", m.throughput);
    printf("Fairness (Jain):     %.4f\n", m.fairness_index);

    return 0;
}
