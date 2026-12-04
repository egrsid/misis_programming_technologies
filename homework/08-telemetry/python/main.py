#!/usr/bin/env python3
from __future__ import annotations

import json
import sys
from typing import Any
from collections.abc import Iterator
from contextlib import contextmanager
from dataclasses import dataclass
from struct import Struct, error as StructError


METRIC_NAMES = ("loc_err", "nav_dev", "notif_ms", "disk_lba")
POSITION_PACKET = Struct("BBB")


@dataclass(frozen=True)
class Metric:
    count: int = 0
    total: int = 0
    maximum: int = 0

    @property
    def mean_floor(self) -> int:
        return self.total // self.count if self.count else 0

    def __add__(self, other: Metric) -> Metric:
        return Metric(
            self.count + other.count,
            self.total + other.total,
            max(self.maximum, other.maximum),
        )


EMPTY_METRIC = Metric()


class MetricStore:
    def __init__(self) -> None:
        self.metrics: dict[str, Metric] = {}

    def get(self, name: str) -> Metric:
        return self.metrics.get(name, EMPTY_METRIC)

    def record(self, name: str, value: int) -> None:
        previous = self.get(name)
        self.metrics[name] = Metric(
            previous.count + 1, previous.total + value, max(previous.maximum, value)
        )

    def __add__(self, other: MetricStore) -> MetricStore:
        merged = MetricStore()
        merged.metrics = self.metrics.copy()
        for name, metric in other.metrics.items():
            merged.metrics[name] = self.get(name) + metric
        return merged

    @contextmanager
    def session(self) -> Iterator[MetricStore]:
        batch_store = MetricStore()
        yield batch_store
        # При ABORT исключение прерывает сессию на yield.
        if batch_store.metrics:
            self.metrics = (self + batch_store).metrics


class BatchAbort(Exception):
    pass


@dataclass(frozen=True)
class Position:
    head: int
    sector: int
    cyl: int

    @property
    def lba(self) -> int:
        return (self.cyl * 16 + self.head) * 63 + self.sector - 1


def wolfram_mask(rule: int, width: int, steps: int) -> tuple[bytes, int]:
    state = 1 << (width // 2)
    full = (1 << width) - 1
    last = width - 1
    patterns = [
        (pattern >> 2, (pattern >> 1) & 1, pattern & 1)
        for pattern in range(8)
        if (rule >> pattern) & 1
    ]

    for _ in range(steps):
        left = ((state << 1) & full) | (state >> last)
        right = (state >> 1) | ((state & 1) << last)
        left_bits = (full ^ left, left)
        center_bits = (full ^ state, state)
        right_bits = (full ^ right, right)

        state = 0
        for left_bit, center_bit, right_bit in patterns:
            state |= left_bits[left_bit] & center_bits[center_bit] & right_bits[right_bit]

    return state.to_bytes((width + 7) // 8, "little"), state.bit_count()


def active_records(
    batch: list[list[Any]], mask: bytes, width: int
) -> Iterator[list[Any]]:
    for record in batch:
        if record[0] in ("QUERY", "ABORT"):
            yield record
        else:
            slot = record[1] % width
            if mask[slot // 8] & (1 << (slot % 8)):
                yield record


def process_telemetry(data: dict[str, Any]) -> list[str]:
    width = data["width"]
    mask, active_cells = wolfram_mask(data["rule"], width, data["steps"])
    global_store = MetricStore()
    log = []

    for batch_idx, batch in enumerate(data["batches"]):
        try:
            with global_store.session() as batch_store:
                for record in active_records(batch, mask, width):
                    op = record[0]
                    if op == "QUERY":
                        name = record[1]
                        metric = global_store.get(name) + batch_store.get(name)
                        log.append(
                            f"{name}:{metric.count}:{metric.total}:{metric.maximum}"
                        )
                    elif op == "ABORT":
                        raise BatchAbort
                    elif op == "LOC":
                        dx, dy = record[2], record[3]
                        if dx >= 0 and dy >= 0:
                            batch_store.record("loc_err", dx + dy)
                    elif op == "NAV":
                        dev = record[2]
                        if dev >= 0:
                            batch_store.record("nav_dev", dev)
                    elif op == "NOTIF":
                        ms = record[2]
                        if ms > 0:
                            batch_store.record("notif_ms", ms)
                    elif op == "CSTRUCT":
                        try:
                            packet = bytes.fromhex(record[2])
                            position = Position(*POSITION_PACKET.unpack(packet))
                        except (ValueError, StructError):
                            continue
                        if position.sector >= 1:
                            batch_store.record("disk_lba", position.lba)
        except BatchAbort:
            log.append(f"abort:{batch_idx}")

    log.append(f"wolfram:{active_cells}")
    for name in METRIC_NAMES:
        metric = global_store.get(name)
        if metric.count:
            log.append(f"total:{name}:{metric.count}:{metric.mean_floor}")
    return log


# TODO: Реализуйте конвейер телеметрии и клеточный автомат Вольфрама,
# используя @dataclass, @property, __add__, менеджер контекста (with) и генераторы.
def solve(data: dict[str, Any]) -> list[str]:
    if data:
        return process_telemetry(data)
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
