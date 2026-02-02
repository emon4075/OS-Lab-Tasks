import sys
import argparse
from collections import deque


# Structure
class Process:
    def __init__(self, pid, arrival, burst):
        self.pid = pid
        self.arrival = arrival
        self.burst = burst
        self.remaining = burst  # Left work
        self.finish_time = 0
        self.start_time = -1


def solve(processes, quantum):
    # Sort strictly by Arrival, then PID
    incoming = sorted(processes, key=lambda x: (x.arrival, x.pid))

    # Ready Queue to store processes
    queue = deque()

    current_time = 0
    completed = []
    gantt = []

    # We need to keep the simulation running if they are in queue and waiting to arrive
    while queue or incoming:

        # Empty Queue but more coming
        if not queue and incoming:
            # Jump time to next arrival
            next_proc = incoming[0]
            if next_proc.arrival > current_time:
                gantt.append(f"IDLE@{current_time}-{next_proc.arrival}")
                current_time = next_proc.arrival

            # Load all processes that arrive exactly at current_time
            while incoming and incoming[0].arrival <= current_time:
                queue.append(incoming.pop(0))

        # Pick next process
        p = queue.popleft()

        if p.start_time == -1:
            p.start_time = current_time

        # For Quantum or Remaining, whichever is smaller
        run_time = min(quantum, p.remaining)

        start_t = current_time
        end_t = current_time + run_time

        # Update state
        p.remaining -= run_time
        current_time = end_t
        gantt.append(f"{p.pid}@{start_t}-{end_t}")

        # Handle Arrivals during this time slice added to the queue
        while incoming and incoming[0].arrival <= current_time:
            queue.append(incoming.pop(0))

        # Check if P is done or needs to re-queue
        if p.remaining == 0:
            p.finish_time = current_time
            completed.append(p)
        else:
            # It still has work, go to back of line
            queue.append(p)

    # Output
    print("ALG RR")
    print("GANTT " + " ".join(gantt))

    total_wait = 0
    total_tat = 0
    for p in completed:
        tat = p.finish_time - p.arrival
        wait = tat - p.burst
        total_wait += wait
        total_tat += tat

    print(
        f"OK: AVG_WAIT {total_wait/len(completed):.2f} AVG_TAT {total_tat/len(completed):.2f}"
    )

if __name__ == "__main__":
    if "--q" not in sys.argv:
        print("ERROR: E_USAGE: missing --q parameter")
        sys.exit(1)

    try:
        q_idx = sys.argv.index("--q")
        quantum = int(sys.argv[q_idx + 1])
        if quantum < 1 or quantum > 1000:
            print("ERROR: E_RANGE: quantum must be in 1..1000")
            sys.exit(1)
    except (IndexError, ValueError):
        print("ERROR: E_USAGE: invalid quantum")
        sys.exit(1)

    lines = sys.stdin.readlines()
    data = []
    seen = set()

    try:
        for line in lines[1:]:  # Skips the header
            line = line.strip()
            if not line:
                continue
            parts = line.split(",")
            if len(parts) != 3:
                print("ERROR: E_INPUT: malformed csv")
                sys.exit(1)

            pid, arr, burst = parts[0].strip(), int(parts[1]), int(parts[2])

            if pid in seen:
                print("ERROR: E_DUPPID: duplicate pid")
                sys.exit(1)
            if arr < 0 or burst <= 0:
                print("ERROR: E_RANGE: invalid time")
                sys.exit(1)

            seen.add(pid)
            data.append(Process(pid, arr, burst))

        solve(data, quantum)

    except ValueError:
        print("ERROR: E_INPUT: non-integer input")
        sys.exit(1)
