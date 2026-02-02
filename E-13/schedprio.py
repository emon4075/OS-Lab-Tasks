import sys


class Process:
    def __init__(self, pid, arrival, burst, priority):
        self.pid = pid
        self.arrival = int(arrival)
        self.burst = int(burst)
        self.base_priority = int(priority)
        self.effective_priority = int(priority)

        self.start_time = 0
        self.completion_time = 0
        self.waiting_time = 0
        self.turnaround_time = 0


def solve(processes):
    # Sort by arrival
    procs = [
        Process(p.pid, p.arrival, p.burst, p.base_priority) for p in processes
    ]  # Make a copy

    current_time = 0
    completed = []
    gantt = []

    while len(completed) < len(processes):

        # Identify Candidates
        remaining = [p for p in procs if p not in completed]
        candidates = [p for p in remaining if p.arrival <= current_time]

        if not candidates:
            next_arrival = min(p.arrival for p in remaining)
            gantt.append(f"IDLE@{current_time}-{next_arrival}")
            current_time = next_arrival
            continue

        # Update Effective Priorities. Rule: Eff_Prio = Base_Prio - (Current_Time - Arrival)
        for p in candidates:
            wait_duration = current_time - p.arrival
            # Aging logic: 1 unit wait = 1 drop in priority value (higher importance)
            p.effective_priority = max(0, p.base_priority - wait_duration)

        # Lowest Effective Prio -> Earliest Arrival -> PID
        candidates.sort(key=lambda x: (x.effective_priority, x.arrival, x.pid))
        winner = candidates[0]

        # 4. Run to Completion
        winner.start_time = current_time
        winner.completion_time = current_time + winner.burst
        winner.turnaround_time = winner.completion_time - winner.arrival
        winner.waiting_time = winner.turnaround_time - winner.burst

        gantt.append(f"{winner.pid}@{winner.start_time}-{winner.completion_time}")
        current_time = winner.completion_time
        completed.append(winner)

    # Output
    print("ALG PRIO AGING")
    print("GANTT " + " ".join(gantt))

    avg_wait = sum(p.waiting_time for p in completed) / len(completed)
    avg_tat = sum(p.turnaround_time for p in completed) / len(completed)
    print(f"OK: AVG_WAIT {avg_wait:.2f} AVG_TAT {avg_tat:.2f}")


if __name__ == "__main__":
    lines = sys.stdin.readlines()
    data = []
    seen = set()

    try:
        for line in lines[1:]: # Skip Header
            line = line.strip()
            if not line:
                continue
            parts = line.split(",")
            if len(parts) != 4:
                print("ERROR: E_INPUT: malformed csv")
                sys.exit(1)

            pid = parts[0].strip()
            arr = int(parts[1])
            burst = int(parts[2])
            prio = int(parts[3])

            if pid in seen:
                print("ERROR: E_DUPPID: duplicate pid")
                sys.exit(1)
            if arr < 0 or burst <= 0:
                print("ERROR: E_RANGE: invalid time")
                sys.exit(1)
            if not (0 <= prio <= 99):
                print("ERROR: E_RANGE: priority must be in 0..99")
                sys.exit(1)

            seen.add(pid)
            data.append(Process(pid, arr, burst, prio))

        solve(data)

    except ValueError:
        print("ERROR: E_INPUT: non-integer input")
        sys.exit(1)
