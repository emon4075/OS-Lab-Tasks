import sys
import csv


# Structure to hold process data
class Process:
    def __init__(self, pid, arrival, burst):
        self.pid = pid
        self.arrival = int(arrival)
        self.burst = int(burst)
        self.start_time = 0
        self.completion_time = 0
        self.waiting_time = 0
        self.turnaround_time = 0


def solve(processes, algo_name):
    procs = [Process(p.pid, p.arrival, p.burst) for p in processes]

    current_time = 0
    completed = []
    gantt = []

    # Move from procs to completed list
    while len(completed) < len(processes):
        # Remaining list
        remaining = [p for p in procs if p not in completed]
        candidates = [p for p in remaining if p.arrival <= current_time]

        if not candidates:
            # Jump time to the next arrival to skip idle loops
            next_arrival = min(p.arrival for p in remaining)
            gantt.append(f"IDLE@{current_time}-{next_arrival}")
            current_time = next_arrival
            continue

        # Winner based on Algorithm
        if algo_name == "FCFS":
            # Sort by Arrival, then PID
            candidates.sort(key=lambda x: (x.arrival, x.pid))
            winner = candidates[0]

        elif algo_name == "SJF":
            # Sort by Burst, then Arrival, then PID
            candidates.sort(key=lambda x: (x.burst, x.arrival, x.pid))
            winner = candidates[0]

        # Run the process
        winner.start_time = current_time
        winner.completion_time = current_time + winner.burst
        winner.turnaround_time = winner.completion_time - winner.arrival
        winner.waiting_time = winner.turnaround_time - winner.burst

        gantt.append(f"{winner.pid}@{winner.start_time}-{winner.completion_time}")

        current_time = winner.completion_time
        completed.append(winner)

    # Output
    print(f"ALG {algo_name}")
    print("GANTT " + " ".join(gantt))

    avg_wait = sum(p.waiting_time for p in completed) / len(completed)
    avg_tat = sum(p.turnaround_time for p in completed) / len(completed)
    print(f"OK: AVG_WAIT {avg_wait:.2f} AVG_TAT {avg_tat:.2f}")


try:
    # Read all lines from Stdin
    lines = sys.stdin.readlines()
    if not lines:
        sys.exit(0)

    # Parse CSV
    data = []
    seen_pids = set()

    # Line 0 is header "pid, arrival, burst"
    for i, line in enumerate(lines[1:]):
        line = line.strip()
        if not line:
            continue
        parts = line.split(",")
        if len(parts) != 3:
            print("ERROR: E_INPUT: malformed csv")
            sys.exit(1)

        pid, arr, burst = parts[0].strip(), int(parts[1]), int(parts[2])

        if pid in seen_pids:
            print("ERROR: E_DUPPID: duplicate pid")
            sys.exit(1)
        if arr < 0 or burst <= 0:
            print("ERROR: E_RANGE: invalid time")
            sys.exit(1)

        seen_pids.add(pid)
        data.append(Process(pid, arr, burst))

    # FCFS (First-Come, First-Served) and SJF (Shortest Job First)
    solve(data, "FCFS")
    solve(data, "SJF")

except ValueError:
    print("ERROR: E_INPUT: non-integer time")
    sys.exit(1)
