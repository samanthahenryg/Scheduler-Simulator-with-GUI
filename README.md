# Scheduler Simulator with CLI + basic ncurses GUI

## Build
make
make ncurses_gui   # optional, requires ncurses

## Usage (CLI)
./scheduler workloads/workload1.txt fifo
./scheduler workloads/workload1.txt sjf
./scheduler workloads/workload1.txt stcf
./scheduler workloads/workload1.txt rr 3
./scheduler workloads/workload1.txt mlfq 3 2 4 8 20
   # example: 3 queues with quantums 2,4,8 and boost_interval 20

## Files
- include/scheduler.h : estructuras y prototipos
- src/algorithms.c : implementa FIFO,SJF,STCF,RR,MLFQ
- src/metrics.c : métricas
- src/scheduler.c : CLI, carga workload, imprime timeline y métricas
- src/gui_ncurses.c : esqueleto de GUI ncurses

## Notes
- Gantt ASCII usa un carácter por unidad de tiempo; para largos horizontes adapta el escalado.
- MLFQ es una implementación simple para propósitos educativos; ajústala (quantums, boost) para tus pruebas.
