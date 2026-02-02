import sys


def solve_fcfs(start, requests):
    moves = 0
    curr = start
    order = []

    for r in requests:
        moves += abs(r - curr)
        curr = r
        order.append(r)

    return order, moves


def solve_sstf(start, requests):
    # Work on Copy
    pending = list(requests)
    curr = start
    moves = 0
    order = []

    while pending:
        best = min(pending, key=lambda x: (abs(x - curr), x))

        moves += abs(best - curr)
        curr = best
        order.append(best)

        # Remove *one* instance of best
        pending.remove(best)

    return order, moves


def solve_scan(start, max_cyl, direction, requests):

    curr = start
    moves = 0
    order = []

    sorted_reqs = sorted(requests)

    left_reqs = [r for r in sorted_reqs if r < start]
    right_reqs = [r for r in sorted_reqs if r >= start]

    if direction == "right":
        # Go Right
        for r in right_reqs:
            moves += abs(r - curr)
            curr = r
            order.append(r)

        # Hit Boundary (Max)
        boundary = max_cyl
        moves += abs(boundary - curr)
        curr = boundary

        # Go Left (Reverse)
        for r in reversed(left_reqs):
            moves += abs(r - curr)
            curr = r
            order.append(r)

    else:
        # Go Left
        for r in reversed(left_reqs):
            moves += abs(r - curr)
            curr = r
            order.append(r)

        # Hit Boundary (0)
        boundary = 0
        moves += abs(boundary - curr)
        curr = boundary

        # Go Right
        for r in right_reqs:
            moves += abs(r - curr)
            curr = r
            order.append(r)

    return order, moves


def solve_cscan(start, max_cyl, direction, requests):
    curr = start
    moves = 0
    order = []

    sorted_reqs = sorted(requests)
    left_reqs = [r for r in sorted_reqs if r < start]
    right_reqs = [r for r in sorted_reqs if r >= start]

    if direction == "right":
        # Right
        for r in right_reqs:
            moves += abs(r - curr)
            curr = r
            order.append(r)

        # Hit Boundary
        moves += abs(max_cyl - curr)
        curr = max_cyl

        # The Jump (Max -> 0)
        moves += abs(0 - curr)
        curr = 0

        # Left (Ascending from 0)
        for r in left_reqs:
            moves += abs(r - curr)
            curr = r
            order.append(r)

    else:
        # Left
        for r in reversed(left_reqs):
            moves += abs(r - curr)
            curr = r
            order.append(r)

        # Hit Boundary
        moves += abs(0 - curr)
        curr = 0

        # The Jump (0 -> Max)
        moves += abs(max_cyl - curr)
        curr = max_cyl

        # Right (Descending from Max)
        for r in reversed(right_reqs):
            moves += abs(r - curr)
            curr = r
            order.append(r)

    return order, moves


if __name__ == "__main__":
    try:
        # Parse Args
        args = sys.argv[1:]
        max_c = -1
        start_pos = -1
        direction = ""

        # Simple loop parser
        for i in range(len(args)):
            if args[i] == "--max" and i + 1 < len(args):
                max_c = int(args[i + 1])
            elif args[i] == "--start" and i + 1 < len(args):
                start_pos = int(args[i + 1])
            elif args[i] == "--dir" and i + 1 < len(args):
                direction = args[i + 1]

        # Validate
        if max_c < 1:
            print("ERROR: E_RANGE: max must be >= 1")
            sys.exit(1)
        if start_pos < 0 or start_pos > max_c:
            print("ERROR: E_RANGE: start must be 0..max")
            sys.exit(1)
        if direction not in ["left", "right"]:
            print("ERROR: E_DIR: invalid direction")
            sys.exit(1)

        # Parse Input Stdin
        lines = sys.stdin.readlines()
        if not lines:
            sys.exit(0)

        # Count (L)
        # Requests
        reqs = list(map(int, lines[1].strip().split()))

        # Validate Requests
        if any(r < 0 or r > max_c for r in reqs):
            print("ERROR: E_RANGE: request cylinders must be in 0..max")
            sys.exit(1)

        # Run Algorithms
        # FCFS
        o, m = solve_fcfs(start_pos, reqs)
        print("ALG FCFS")
        print(f"OK: ORDER {' '.join(map(str, o))}")
        print(f"OK: MOVES {m}")

        # SSTF
        o, m = solve_sstf(start_pos, reqs)
        print("ALG SSTF")
        print(f"OK: ORDER {' '.join(map(str, o))}")
        print(f"OK: MOVES {m}")

        # SCAN
        o, m = solve_scan(start_pos, max_c, direction, reqs)
        print("ALG SCAN")
        print(f"OK: ORDER {' '.join(map(str, o))}")
        print(f"OK: MOVES {m}")

        # C-SCAN
        o, m = solve_cscan(start_pos, max_c, direction, reqs)
        print("ALG C-SCAN")
        print(f"OK: ORDER {' '.join(map(str, o))}")
        print(f"OK: MOVES {m}")

    except (ValueError, IndexError):
        print("ERROR: E_INPUT: malformed input")
        sys.exit(1)
