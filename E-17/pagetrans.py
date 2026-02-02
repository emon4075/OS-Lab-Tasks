import sys


def solve():
    # Parse the arguments
    pagesize = -1
    tlb_size = -1

    args = sys.argv[1:]
    for i in range(len(args)):
        if args[i] == "--pagesize" and (i + 1) < len(args):
            pagesize = int(args[(i + 1)])
        elif args[i] == "--tlb" and (i + 1) < len(args):
            tlb_size = int(args[(i + 1)])

    if pagesize < 256 or pagesize > 65536:
        print("ERROR: E_INPUT: invalid pagesize")
        sys.exit(1)
    if tlb_size < 0 or tlb_size > 64:
        print("ERROR: E_INPUT: invalid tlb size")
        sys.exit(1)

    # Read the input data
    lines = sys.stdin.readlines()
    clean_lines = [l.strip() for l in lines if l.strip()]
    ptr = 0

    try:
        # Read N
        N = int(clean_lines[ptr])
        ptr += 1

        # Read Page Table
        # vpn -> {'pfn': pfn, 'valid': valid}
        page_table = {}
        for _ in range(N):
            parts = list(map(int, clean_lines[ptr].split()))
            vpn, pfn, valid = parts[0], parts[1], parts[2]
            page_table[vpn] = {"pfn": pfn, "valid": valid}
            ptr += 1

        # Read Number of Queries
        Q = int(clean_lines[ptr])
        ptr += 1

        queries = []
        for _ in range(Q):
            queries.append(int(clean_lines[ptr]))
            ptr += 1

    except (IndexError, ValueError):
        print("ERROR: E_INPUT: malformed input")
        sys.exit(1)

    # Simulation
    tlb = [None] * tlb_size if tlb_size > 0 else []

    tlb_hits = 0
    tlb_misses = 0

    for vaddr in queries:
        vpn = vaddr // pagesize
        offset = vaddr % pagesize

        pfn = -1
        hit = False
        fault = False

        # Check TLB
        if tlb_size > 0:
            tlb_index = vpn % tlb_size
            entry = tlb[tlb_index]

            if entry and entry["vpn"] == vpn:
                # TLB HIT
                hit = True
                pfn = entry["pfn"]
                tlb_hits += 1
            else:
                # TLB MISS
                tlb_misses += 1

        # If not in TLB then check Page Table
        if pfn == -1:
            if vpn in page_table and page_table[vpn]["valid"] == 1:
                pfn = page_table[vpn]["pfn"]

                # Update TLB only on success
                if tlb_size > 0:
                    tlb_index = vpn % tlb_size
                    tlb[tlb_index] = {"vpn": vpn, "pfn": pfn}
            else:
                fault = True

        # Output Result
        if fault:
            print(f"OK: VA {vaddr} -> PAGEFAULT")
        else:
            paddr = (pfn * pagesize) + offset

            base_msg = f"OK: VA {vaddr} -> PA {paddr}"

            if tlb_size > 0:
                status = "TLB HIT" if hit else "TLB MISS"
                print(f"{base_msg} ({status})")
            else:
                print(base_msg)
    if tlb_size > 0:
        print(f"OK: TLB_HITS {tlb_hits} TLB_MISSES {tlb_misses}")


if __name__ == "__main__":
    solve()
