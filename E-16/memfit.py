import sys


# Creates Copy
def get_blocks(original_blocks):
    return list(original_blocks)


def solve(algo_name, original_blocks, processes):
    # Copy
    blocks = get_blocks(original_blocks)

    allocations = []
    success_count = 0

    print(f"ALG {algo_name}")

    for i, p_size in enumerate(processes):
        chosen_idx = -1

        if algo_name == "FIRST_FIT":
            # Search from index 0 to end
            for idx, b_size in enumerate(blocks):
                if b_size >= p_size:
                    chosen_idx = idx
                    break

        elif algo_name == "BEST_FIT":
            # Find the SMALLEST block that fits
            best_diff = float("inf")
            for idx, b_size in enumerate(blocks):
                if b_size >= p_size:
                    diff = b_size - p_size
                    if diff < best_diff:
                        best_diff = diff
                        chosen_idx = idx

        elif algo_name == "WORST_FIT":
            # Find the LARGEST block that fits
            worst_diff = -1
            for idx, b_size in enumerate(blocks):
                if b_size >= p_size:
                    diff = b_size - p_size
                    if diff > worst_diff:
                        worst_diff = diff
                        chosen_idx = idx

        # Allocate or Fail
        if chosen_idx != -1:
            # Success
            allocations.append(f"PROC {i} SIZE {p_size} -> BLOCK {chosen_idx}")
            blocks[chosen_idx] -= p_size  # Shrink the block
            success_count += 1
        else:
            # Failure
            allocations.append(f"PROC {i} SIZE {p_size} -> FAIL")

    # Output Results
    for line in allocations:
        print(line)
    print(f"OK: ALLOCATED {success_count}/{len(processes)}")


if __name__ == "__main__":
    try:
        lines = sys.stdin.readlines()
        if not lines:
            sys.exit(0)

        clean_lines = [l.strip() for l in lines if l.strip()]
        if len(clean_lines) < 4:
            pass

        # Block Count
        try:
            B = int(clean_lines[0])
            if B < 0:
                raise ValueError
        except:
            print("ERROR: E_INPUT: invalid block count")
            sys.exit(1)

        # Block Sizes
        try:
            blocks = list(map(int, clean_lines[1].split()))
            if len(blocks) != B:
                raise ValueError
            if any(x < 0 for x in blocks):
                raise ValueError
        except:
            print("ERROR: E_INPUT: invalid block sizes")
            sys.exit(1)

        # Process Count
        try:
            P = int(clean_lines[2])
            if P < 0:
                raise ValueError
        except:
            print("ERROR: E_INPUT: invalid process count")
            sys.exit(1)

        # Process Sizes
        try:
            procs = list(map(int, clean_lines[3].split()))
            if len(procs) != P:
                raise ValueError
            if any(x <= 0 for x in procs):
                raise ValueError
        except:
            print("ERROR: E_INPUT: invalid process sizes")
            sys.exit(1)

        solve("FIRST_FIT", blocks, procs)
        solve("BEST_FIT", blocks, procs)
        solve("WORST_FIT", blocks, procs)

    except (ValueError, IndexError):
        print("ERROR: E_INPUT: malformed input")
        sys.exit(1)
