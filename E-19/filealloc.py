import sys


# Creates Copy
def get_free_set(free_list):
    return set(free_list)


# CONTIGUOUS
def solve_contiguous(total_blocks, free_list, files):
    print("ALG CONTIGUOUS")

    # We use a set for fast lookup, but we need to scan the whole disk range (0..N-1)
    free_set = get_free_set(free_list)

    for fname, fsize in files:
        start_block = -1

        # Naive scan
        # We want the smallest start block
        for i in range(total_blocks):
            if i + fsize > total_blocks:
                break

            is_valid = True
            for k in range(i, i + fsize):
                if k not in free_set:
                    is_valid = False
                    break

            if is_valid:
                start_block = i
                break

        if start_block != -1:
            # Allocate!
            print(f"FILE {fname} -> START {start_block} LEN {fsize}")
            # Remove from free set
            for k in range(start_block, start_block + fsize):
                free_set.remove(k)
        else:
            print(f"FILE {fname} -> FAIL")


# LINKED
def solve_linked(total_blocks, free_list, files):
    print("ALG LINKED")
    free_set = get_free_set(free_list)

    for fname, fsize in files:
        # Check if enough blocks exist
        if len(free_set) >= fsize:
            # Pick the smallest available blocks
            # We sort the available ones and take the top 'fsize'
            available = sorted(list(free_set))
            allocated = available[:fsize]

            # Remove from pool
            for b in allocated:
                free_set.remove(b)

            # CHAIN b1->b2->...
            chain_str = "->".join(map(str, allocated))
            print(f"FILE {fname} -> CHAIN {chain_str}")
        else:
            print(f"FILE {fname} -> FAIL")


# INDEXED
def solve_indexed(total_blocks, free_list, files):
    print("ALG INDEXED")
    free_set = get_free_set(free_list)

    for fname, fsize in files:
        needed = fsize + 1  # Data + Index

        if len(free_set) >= needed:
            available = sorted(list(free_set))

            # First block is Index
            index_block = available[0]
            # Remaining blocks are Data
            data_blocks = available[1:needed]

            # Remove from pool
            free_set.remove(index_block)
            for b in data_blocks:
                free_set.remove(b)

            # INDEX i DATA b1,b2,...
            data_str = ",".join(map(str, data_blocks))
            print(f"FILE {fname} -> INDEX {index_block} DATA {data_str}")
        else:
            print(f"FILE {fname} -> FAIL")


if __name__ == "__main__":
    try:
        lines = sys.stdin.readlines()
        clean = [l.strip() for l in lines if l.strip()]
        if not clean:
            sys.exit(0)

        N = int(clean[0])

        F = int(clean[1])

        if F > 0:
            free_list = list(map(int, clean[2].split()))
        else:
            free_list = []

        if len(set(free_list)) != len(free_list):
            print("ERROR: E_DUPBLOCK: free block list must contain unique IDs")
            sys.exit(1)
        if any(b < 0 or b >= N for b in free_list):
            print("ERROR: E_RANGE: block id out of range")
            sys.exit(1)

        M_idx = 3

        if F == 0:
            pass

        M = int(clean[3])

        files = []
        # Name Size
        for i in range(M):
            parts = clean[4 + i].split()
            name = parts[0]
            size = int(parts[1])
            if size <= 0:
                print("ERROR: E_RANGE: file size must be > 0")
                sys.exit(1)
            files.append((name, size))

        # Run Simulations
        solve_contiguous(N, free_list, files)
        solve_linked(N, free_list, files)
        solve_indexed(N, free_list, files)

    except (ValueError, IndexError):
        print("ERROR: E_INPUT: malformed input")
        sys.exit(1)
