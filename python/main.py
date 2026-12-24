"""Racoon entrypoint."""
import json
import sys
from solve import solve

if __name__ == "__main__":
    print(json.dumps(solve(json.load(sys.stdin))))
