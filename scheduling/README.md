# CPU scheduling and signals

Run `make` from the repository root. The [scheduler](scheduler.c) reads up to ten rows of **process ID, arrival tick, burst length** from [data.txt](data.txt). It sorts simultaneous arrivals by ID. The trace uses half-open intervals, so `[2,6)` means four ticks of work.

```sh
./build/scheduler fcfs scheduling/data.txt
./build/scheduler sjf scheduling/data.txt
./build/scheduler rr scheduling/data.txt 2
```

| Policy | Mean turnaround | Mean waiting | Mean response |
|---|---:|---:|---:|
| First come, first served | 12.29 | 8.00 | 8.00 |
| Shortest job first | 9.14 | 4.86 | 4.86 |
| Round robin, quantum 2 | 13.43 | 9.14 | 3.43 |

On this workload, shortest job first reduces mean waiting time but leaves P3 waiting 21 ticks. Round robin gives P3 a first turn after one tick. New arrivals join the queue before a job whose time slice just expired.

Turnaround measures arrival to completion. Waiting subtracts the burst from turnaround. Response measures arrival to first dispatch.

## Explore the timeline

![CPU slices by job for first come, shortest job and round robin](schedule.svg)

Open [timeline.html](timeline.html) locally in a browser. The file works offline. Press **Play** to advance one tick at a time, drag the time slider to inspect a dispatch or select a job in the table to highlight all its slices. The round-robin quantum ranges from one to eight ticks, the longest burst in this workload.

Try selecting P3 and changing the quantum from two to eight. At eight ticks, every job can finish in its first slice and the round-robin order matches first come, first served.

The [exporter](export.py) runs the C scheduler for every displayed policy and time slice. The browser only replays those results. Run `make timeline` to regenerate `build/timeline.html` and `build/schedule.svg`.

## Watch the workers

```sh
./build/scheduler rr scheduling/data.txt 2 --tick-ms 50
```

By default the model advances without sleeping. With `--tick-ms` each active tick takes the chosen number of milliseconds. Idle gaps still advance instantly. Each job gets a [child process](worker.c) that counts triangular numbers. The scheduler suspends and resumes the same PID across slices, then terminates and reaps it. Counts vary with the CPU and starting value. Scheduling metrics depend only on the workload and policy.

```mermaid
stateDiagram-v2
    [*] --> Ready : arrival
    Ready --> Running : dispatch and SIGCONT
    Running --> Stopped : quantum expires with work left
    Stopped --> Ready : SIGSTOP confirmed by waitpid
    Running --> Finished : burst exhausted
    Finished --> [*] : SIGTERM and waitpid
```

On first dispatch, the worker stops itself after `exec`. The parent waits for that acknowledgment before sending `SIGCONT`. With round robin it waits for the current worker to stop before starting the next one.

## Control an agent from another terminal

Run `./build/agent build/agent.pid scheduling/text.txt` in one terminal and `./build/controller build/agent.pid` in another. The [agent](agent.c) prints the file at startup. The [controller](controller.c) accepts `read` to reload it, `stop` and `continue` to suspend and resume, and `exit` to shut down both processes. Ctrl+C in the controller also requests shutdown. The local PID file is locked while the agent is running.
