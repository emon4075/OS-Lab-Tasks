import sys


def solve():
    try:
        lines = sys.stdin.readlines()
        if not lines:
            return

        def get_line(idx):
            while idx < len(lines):
                line = lines[idx].strip()
                if line and not line.startswith("#"):
                    return line, idx + 1
                idx += 1
            return None, idx

        idx = 0

        # Read Dimensions
        line, idx = get_line(idx)
        if not line:
            return
        R = int(line)

        line, idx = get_line(idx)
        P = int(line)

        # Read Total Resources in System
        line, idx = get_line(idx)
        total_resources = list(map(int, line.split()))

        # Read Max Matrix
        max_matrix = []
        for _ in range(P):
            line, idx = get_line(idx)
            max_matrix.append(list(map(int, line.split())))

        # Read Allocated Matrix
        alloc_matrix = []
        for _ in range(P):
            line, idx = get_line(idx)
            alloc_matrix.append(list(map(int, line.split())))

    except (ValueError, IndexError):
        print("ERROR: E_INPUT: malformed input")
        sys.exit(1)

    # 2. Calculate Initial State
    # Need[i][j] = Max[i][j] - Alloc[i][j]
    need_matrix = []
    for i in range(P):
        row = []
        for j in range(R):
            need = max_matrix[i][j] - alloc_matrix[i][j]
            if need < 0:
                print("ERROR: E_Sanity: alloc > max")
                sys.exit(1)
            row.append(need)
        need_matrix.append(row)

    # Calculate Currently Available
    # Available = Total_System - Sum(Allocated_to_all)
    current_alloc_sum = [0] * R
    for i in range(P):
        for j in range(R):
            current_alloc_sum[j] += alloc_matrix[i][j]

    available = []
    for j in range(R):
        avail = total_resources[j] - current_alloc_sum[j]
        if avail < 0:
            print("ERROR: E_Sanity: total alloc > system capacity")
            sys.exit(1)
        available.append(avail)

    # The Safety Algorithm
    finish = [False] * P
    safe_seq = []

    while len(safe_seq) < P:
        progress_made = False

        for i in range(P):
            if not finish[i]:
                # Check if Need <= Available
                can_allocate = True
                for j in range(R):
                    if need_matrix[i][j] > available[j]:
                        can_allocate = False
                        break

                if can_allocate:
                    # Pretend to run process:
                    for j in range(R):
                        available[j] += alloc_matrix[i][j]

                    finish[i] = True
                    safe_seq.append(f"P{i}")
                    progress_made = True

        if not progress_made:
            # Deadlock detected.
            print("FAIL: UNSAFE")
            sys.exit(0)

    # 4. Success Output
    print("OK: SAFE " + " ".join(safe_seq))


if __name__ == "__main__":
    solve()
