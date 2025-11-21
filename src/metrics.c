#include <stdio.h>
#include <math.h>
#include "scheduler.h"

/* calculate metrics from processes after scheduling */
void calculate_metrics(process_t processes[], int n, int total_time, timeline_event_t timeline[], int timeline_len, metrics_t *m) {
    double sum_tat=0, sum_wt=0, sum_rt=0;
    double busy_time=0;
    for (int i=0;i<n;i++) {
        sum_tat += processes[i].turnaround_time;
        sum_wt += processes[i].waiting_time;
        sum_rt += processes[i].response_time;
    }
    for (int i=0;i<timeline_len;i++) if (timeline[i].pid != -1) busy_time += timeline[i].duration;

    m->avg_turnaround_time = sum_tat / n;
    m->avg_waiting_time = sum_wt / n;
    m->avg_response_time = sum_rt / n;
    m->cpu_utilization = (total_time>0) ? (busy_time / total_time) * 100.0 : 0.0;
    m->throughput = (double)n / (double) (total_time>0? total_time:1);

    // Jain's fairness over turnaround times xi
    double sum_x = 0, sum_x2 = 0;
    for (int i=0;i<n;i++) {
        double xi = (double) processes[i].turnaround_time;
        sum_x += xi;
        sum_x2 += xi*xi;
    }
    if (sum_x2 == 0) m->fairness_index = 1.0;
    else m->fairness_index = (sum_x*sum_x) / ( (double)n * sum_x2 );
}
