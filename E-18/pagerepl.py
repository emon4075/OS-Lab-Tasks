import sys


# FIFO
# Use a 'pointer' that moves circularly (0 -> 1 -> 2 -> 0)
def run_fifo(size, pages):
    frames = [-1] * size
    pointer = 0
    faults = 0

    for page in pages:
        if page not in frames:
            faults += 1
            # Replace at current pointer
            frames[pointer] = page
            pointer = (pointer + 1) % size

    return faults, frames


# LRU
def run_lru(size, pages):
    frames = [-1] * size
    last_used = [-1] * size
    faults = 0
    time = 0

    for page in pages:
        time += 1

        if page in frames:
            idx = frames.index(page)
            last_used[idx] = time
        else:
            # MISS
            faults += 1

            # Look for empty slot first
            if -1 in frames:
                empty_idx = frames.index(-1)
                frames[empty_idx] = page
                last_used[empty_idx] = time
            else:
                victim_idx = last_used.index(min(last_used))
                frames[victim_idx] = page
                last_used[victim_idx] = time

    return faults, frames


# OPT
def run_opt(size, pages):
    frames = [-1] * size
    faults = 0

    for i, page in enumerate(pages):
        if page in frames:
            continue  # Hit

        # MISS
        faults += 1

        if -1 in frames:
            # Fill empty slot
            frames[frames.index(-1)] = page
        else:
            # Evict based on future use
            furthest_dist = -1
            victim_idx = -1

            # Check every frame
            for f_idx, f_page in enumerate(frames):
                try:
                    dist = pages[i + 1 :].index(f_page)
                except ValueError:
                    dist = float("inf")

                if dist > furthest_dist:
                    furthest_dist = dist
                    victim_idx = f_idx

            frames[victim_idx] = page

    return faults, frames


if __name__ == "__main__":
    try:
        # Parse Arguments
        if len(sys.argv) != 3 or sys.argv[1] != "--frames":
            pass  # To Prevent Unwanted Crash

        frames_count = int(sys.argv[2])
        if frames_count < 1 or frames_count > 64:
            print("ERROR: E_RANGE: frames must be 1..64")
            sys.exit(1)

        # Parse Input
        lines = sys.stdin.readlines()
        if not lines:
            sys.exit(0)

        if len(lines) < 2:
            raise ValueError

        page_list = list(map(int, lines[1].strip().split()))
        if any(p < 0 for p in page_list):
            print("ERROR: E_RANGE: page numbers must be >= 0")
            sys.exit(1)

        # Run Simulations
        algos = [("FIFO", run_fifo), ("LRU", run_lru), ("OPT", run_opt)]

        for name, func in algos:
            f, final_frames = func(frames_count, page_list)
            print(f"ALG {name}")
            print(f"OK: FAULTS {f}")
            # Format list: [2, 1, 3] -> "2 1 3"
            final_str = " ".join(map(str, final_frames))
            print(f"OK: FINAL {final_str}")

    except (ValueError, IndexError):
        print("ERROR: E_INPUT: malformed input")
        sys.exit(1)
