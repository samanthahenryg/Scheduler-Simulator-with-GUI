#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scheduler.h"

/* helper: sort by arrival then pid */
static int cmp_arrival(const void *a, const void *b) {
    const process_t *pa = a;
    const process_t *pb = b;
    if (pa->arrival_time != pb->arrival_time) return pa->arrival_time - pb->arrival_time;
    return pa->pid - pb->pid;
}

void copy_processes(process_t dst[], process_t src[], int n) {
    for (int i = 0; i < n; ++i) dst[i] = src[i];
}

/* FIFO: non-preemptive, in arrival order */
int schedule_fifo(process_t processes[], int n, timeline_event_t timeline[]) {
    process_t procs[MAX_PROCS];
    copy_processes(procs, processes, n);
    qsort(procs, n, sizeof(process_t), cmp_arrival);

    int time = 0;
    int tindex = 0;
    for (int i = 0; i < n; ++i) {
        if (time < procs[i].arrival_time) {
            // idle until arrival
            timeline[tindex++] = (timeline_event_t){time, -1, procs[i].arrival_time - time};
            time = procs[i].arrival_time;
        }
        procs[i].start_time = time;
        procs[i].remaining_time = procs[i].burst_time;
        timeline[tindex++] = (timeline_event_t){time, procs[i].pid, procs[i].burst_time};
        time += procs[i].burst_time;
        procs[i].completion_time = time;
        procs[i].turnaround_time = procs[i].completion_time - procs[i].arrival_time;
        procs[i].waiting_time = procs[i].turnaround_time - procs[i].burst_time;
        procs[i].response_time = procs[i].start_time - procs[i].arrival_time;
    }
    // copy back results
    for (int i = 0; i < n; ++i) {
        // find by pid in original array and update
    }
    return tindex ? timeline[tindex-1].time + timeline[tindex-1].duration : time;
}

/* SJF: non-preemptive, among arrived choose shortest burst */
int schedule_sjf(process_t processes[], int n, timeline_event_t timeline[]) {
    process_t procs[MAX_PROCS];
    copy_processes(procs, processes, n);
    for (int i=0;i<n;i++) {
        procs[i].remaining_time = procs[i].burst_time;
        procs[i].start_time = -1;
        procs[i].completion_time = -1;
    }
    int t=0, finished=0, tindex=0;
    while (finished < n) {
        // find candidates (arrived, not completed)
        int chosen = -1;
        for (int i=0;i<n;i++) if (procs[i].arrival_time <= t && procs[i].completion_time==-1) {
            if (chosen==-1 || procs[i].burst_time < procs[chosen].burst_time ||
               (procs[i].burst_time==procs[chosen].burst_time && procs[i].arrival_time < procs[chosen].arrival_time))
                chosen = i;
        }
        if (chosen==-1) {
            // idle
            timeline[tindex++] = (timeline_event_t){t, -1, 1};
            t++;
            continue;
        }
        // run chosen to completion
        procs[chosen].start_time = (procs[chosen].start_time==-1)? t : procs[chosen].start_time;
        int dur = procs[chosen].burst_time;
        timeline[tindex++] = (timeline_event_t){t, procs[chosen].pid, dur};
        t += dur;
        procs[chosen].completion_time = t;
        procs[chosen].turnaround_time = procs[chosen].completion_time - procs[chosen].arrival_time;
        procs[chosen].waiting_time = procs[chosen].turnaround_time - procs[chosen].burst_time;
        procs[chosen].response_time = procs[chosen].start_time - procs[chosen].arrival_time;
        finished++;
    }
    return t;
}

/* STCF: preemptive SJF - shortest remaining time first */
int schedule_stcf(process_t processes[], int n, timeline_event_t timeline[]) {
    process_t procs[MAX_PROCS];
    copy_processes(procs, processes, n);
    for (int i=0;i<n;i++) {
        procs[i].remaining_time = procs[i].burst_time;
        procs[i].start_time = -1;
        procs[i].completion_time = -1;
    }
    int t=0, finished=0, tindex=0;
    while (finished < n) {
        // pick process with smallest remaining among arrived
        int chosen=-1;
        for (int i=0;i<n;i++) if (procs[i].arrival_time <= t && procs[i].remaining_time>0) {
            if (chosen==-1 || procs[i].remaining_time < procs[chosen].remaining_time ||
               (procs[i].remaining_time==procs[chosen].remaining_time && procs[i].arrival_time < procs[chosen].arrival_time))
                chosen = i;
        }
        if (chosen==-1) {
            timeline[tindex++] = (timeline_event_t){t, -1, 1};
            t++;
            continue;
        }
        if (procs[chosen].start_time==-1) procs[chosen].start_time = t;
        // run 1 time unit (preemptive)
        int run_pid = procs[chosen].pid;
        int dur = 1;
        // try to coalesce consecutive same pid to reduce timeline events
        if (tindex>0 && timeline[tindex-1].pid == run_pid && timeline[tindex-1].time + timeline[tindex-1].duration == t) {
            timeline[tindex-1].duration += dur;
        } else {
            timeline[tindex++] = (timeline_event_t){t, run_pid, dur};
        }
        procs[chosen].remaining_time -= dur;
        t += dur;
        if (procs[chosen].remaining_time == 0) {
            procs[chosen].completion_time = t;
            procs[chosen].turnaround_time = procs[chosen].completion_time - procs[chosen].arrival_time;
            procs[chosen].waiting_time = procs[chosen].turnaround_time - procs[chosen].burst_time;
            procs[chosen].response_time = procs[chosen].start_time - procs[chosen].arrival_time;
            finished++;
        }
    }
    return t;
}

/* Round Robin */
int schedule_rr(process_t processes[], int n, int quantum, timeline_event_t timeline[]) {
    process_t procs[MAX_PROCS];
    copy_processes(procs, processes, n);
    for (int i=0;i<n;i++) {
        procs[i].remaining_time = procs[i].burst_time;
        procs[i].start_time = -1;
        procs[i].completion_time = -1;
    }
    int t=0, finished=0, tindex=0;
    int qhead=0, qtail=0;
    int queue[MAX_PROCS];
    int enqueued[MAX_PROCS] = {0};

    while (finished < n) {
        // enqueue newly arrived
        for (int i=0;i<n;i++) if (procs[i].arrival_time <= t && !enqueued[i] && procs[i].remaining_time>0) {
            queue[qtail++]=i; enqueued[i]=1;
        }
        if (qhead==qtail) {
            // idle
            timeline[tindex++] = (timeline_event_t){t, -1, 1};
            t++;
            continue;
        }
        int idx = queue[qhead++]; // pop
        int pid = procs[idx].pid;
        if (procs[idx].start_time==-1) procs[idx].start_time = t;
        int slice = (procs[idx].remaining_time < quantum) ? procs[idx].remaining_time : quantum;
        // coalesce
        if (tindex>0 && timeline[tindex-1].pid == pid && timeline[tindex-1].time + timeline[tindex-1].duration == t) {
            timeline[tindex-1].duration += slice;
        } else {
            timeline[tindex++] = (timeline_event_t){t, pid, slice};
        }
        t += slice;
        procs[idx].remaining_time -= slice;
        // enqueue newly arrived during slice
        for (int i=0;i<n;i++) if (!enqueued[i] && procs[i].arrival_time <= t && procs[i].remaining_time>0) {
            queue[qtail++]=i; enqueued[i]=1;
        }
        if (procs[idx].remaining_time > 0) {
            queue[qtail++]=idx; // requeue
        } else {
            procs[idx].completion_time = t;
            procs[idx].turnaround_time = procs[idx].completion_time - procs[idx].arrival_time;
            procs[idx].waiting_time = procs[idx].turnaround_time - procs[idx].burst_time;
            procs[idx].response_time = procs[idx].start_time - procs[idx].arrival_time;
            finished++;
        }
    }
    return t;
}

/* MLFQ: simple implementation with num_queues, quantums[], boost_interval */
int schedule_mlfq(process_t processes[], int n, int num_queues, int quantums[], int boost_interval, timeline_event_t timeline[]) {
    process_t procs[MAX_PROCS];
    copy_processes(procs, processes, n);
    for (int i=0;i<n;i++){
        procs[i].remaining_time = procs[i].burst_time;
        procs[i].start_time = -1;
        procs[i].completion_time = -1;
    }
    int t=0, finished=0, tindex=0;
    // queues store indices
    int qheads[16]={0}, qtails[16]={0};
    int queues[16][MAX_PROCS];
    if (num_queues>16) num_queues=16;
    int enqueued[MAX_PROCS]={0};
    int time_since_boost=0;

    while (finished < n) {
        // boost periodically
        if (boost_interval>0 && time_since_boost >= boost_interval) {
            // move everything to queue 0
            for (int q=1;q<num_queues;q++){
                while (qheads[q] < qtails[q]) {
                    int idx = queues[q][qheads[q]++];
                    queues[0][qtails[0]++] = idx;
                }
                qheads[q]=qtails[q]=0;
            }
            time_since_boost=0;
        }
        // enqueue new arrivals into highest priority (queue 0)
        for (int i=0;i<n;i++) if (procs[i].arrival_time <= t && !enqueued[i] && procs[i].remaining_time>0) {
            queues[0][qtails[0]++] = i; enqueued[i]=1;
        }
        // find highest non-empty queue
        int qidx = -1;
        for (int q=0;q<num_queues;q++) if (qheads[q] < qtails[q]) { qidx=q; break; }
        if (qidx==-1) {
            timeline[tindex++] = (timeline_event_t){t, -1, 1};
            t++; time_since_boost++; continue;
        }
        int idx = queues[qidx][qheads[qidx]++];
        int pid = procs[idx].pid;
        if (procs[idx].start_time==-1) procs[idx].start_time = t;
        int quantum = quantums[qidx];
        int slice = (procs[idx].remaining_time < quantum) ? procs[idx].remaining_time : quantum;
        if (tindex>0 && timeline[tindex-1].pid == pid && timeline[tindex-1].time + timeline[tindex-1].duration == t)
            timeline[tindex-1].duration += slice;
        else
            timeline[tindex++] = (timeline_event_t){t, pid, slice};
        t += slice; time_since_boost += slice;
        procs[idx].remaining_time -= slice;
        // if used full quantum and still has time -> demote (to next queue)
        if (procs[idx].remaining_time > 0) {
            int next_q = (qidx+1 < num_queues) ? qidx+1 : qidx;
            queues[next_q][qtails[next_q]++] = idx;
        } else {
            procs[idx].completion_time = t;
            procs[idx].turnaround_time = procs[idx].completion_time - procs[idx].arrival_time;
            procs[idx].waiting_time = procs[idx].turnaround_time - procs[idx].burst_time;
            procs[idx].response_time = procs[idx].start_time - procs[idx].arrival_time;
            finished++;
        }
        // enqueue arrivals during slice
        for (int i=0;i<n;i++) if (!enqueued[i] && procs[i].arrival_time <= t && procs[i].remaining_time>0) {
            queues[0][qtails[0]++] = i; enqueued[i]=1;
        }
    }
    return t;
}
