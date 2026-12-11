# Starter for the Fulmis assessment. Reads one command per line and prints one line per command.
# Run: python3 starter.py < examples/level1.in
import sys


def main():
    out = []
    for line in sys.stdin:
        parts = line.split()
        if not parts:
            continue
        cmd, args = parts[0], parts[1:]
        if cmd == "INIT":
            blocks, block_size = int(args[0]), int(args[1])
            out.append("ok")
        elif cmd == "ADD":
            rid, p, m = args[0], int(args[1]), int(args[2])
            out.append("TODO")
        elif cmd == "STEP":
            out.append("TODO")
        else:
            out.append("TODO")
    print("\n".join(out))


main()
