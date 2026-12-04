#!/usr/bin/env python3
from __future__ import annotations

import json
import sys
from typing import Any


# TODO: Реализуйте конвейер телеметрии и клеточный автомат Вольфрама,
# используя @dataclass, @property, __add__, менеджер контекста (with) и генераторы.
def solve(data: dict[str, Any]) -> list[str]:
    _ = data
    return []


def main() -> None:
    raw = sys.stdin.read()
    if not raw.strip():
        print("[]")
        return
    data = json.loads(raw)
    res = solve(data)
    sys.stdout.write(json.dumps(res, ensure_ascii=False, separators=(",", ":")))


if __name__ == "__main__":
    main()
