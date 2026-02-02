import sys


def has_cycle(adj_matrix, num_procs):
    # DFS for cycle detection
    visited = [False] * num_procs  # List of False Values
    recursion_stack = [False] * num_procs

    def dfs(u):
        visited[u] = True
        recursion_stack[u] = True

        # Check all neighbors
        for v in range(num_procs):
            # If there is an edge u -> v
            if adj_matrix[u][v] == 1:
                if not visited[v]:
                    if dfs(v):
                        return True
                elif recursion_stack[v]:
                    return True

        # Remove from recursion stack
        recursion_stack[u] = False
        return False

    # Check for disconnected components
    for i in range(num_procs):
        if not visited[i]:
            if dfs(i):
                return True

    return False


if __name__ == "__main__":
    try:
        lines = sys.stdin.readlines()
        # 0 1 0 (P0 waits for P1)
        # 0 0 1 (P1 waits for P2)
        # 1 0 0 (P2 waits for P0)

        if not lines:
            sys.exit(0)

        N = int(lines[0].strip())
        matrix = []

        for i in range(N):
            row = list(map(int, lines[i + 1].strip().split()))
            if len(row) != N:
                print("ERROR: E_INPUT: matrix dimension mismatch")
                sys.exit(1)
            matrix.append(row)

        if has_cycle(matrix, N):
            print("FAIL: DEADLOCK DETECTED")
        else:
            print("OK: NO DEADLOCK")

    except (ValueError, IndexError):
        print("ERROR: E_INPUT: malformed input")
        sys.exit(1)
