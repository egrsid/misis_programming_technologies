"""Shared input and evaluation harness. The outcome table stays outside the policy."""

import argparse
from pathlib import Path

import numpy as np
import pandas as pd

DATA = Path(__file__).resolve().parent / "data"
FEATURES = ["placed", "items", "planned", "ready", "is_B", "is_C"]


def load():
    orders = pd.read_csv(DATA / "orders.csv")
    outcomes = (
        pd.read_csv(DATA / "outcomes.csv").set_index("order_id").loc[orders.order_id]
    )
    return orders, outcomes.reset_index()


def arrays(orders):
    return orders.assign(is_B=orders.warehouse == "B", is_C=orders.warehouse == "C")[
        FEATURES
    ].to_numpy(float)


def baseline(day):
    return (
        day.loc[day.ready == 0]
        .sort_values(["planned", "order_id"])
        .order_id.head(20)
        .tolist()
    )


def validate(day, selected):
    if not isinstance(selected, list) or len(selected) > 20:
        raise ValueError("Ожидается список максимум из 20 заказов")
    if any(
        isinstance(i, bool) or not isinstance(i, (int, np.integer)) for i in selected
    ):
        raise ValueError("Нужны целые идентификаторы")
    if len(set(selected)) != len(selected) or not set(selected).issubset(day.order_id):
        raise ValueError("Повтор или чужой заказ")


def evaluate(solution, period="valid", model="risk", verbose=True):
    orders, outcomes = load()
    days = sorted(orders.day.unique())
    train = orders.day.isin(days[:28])
    target = days[28:35] if period == "valid" else days[35:]
    x = arrays(orders.loc[train])
    y = outcomes.loc[train, "late"].to_numpy()
    results = []
    for date in target:
        mask = orders.day == date
        day = orders.loc[mask].reset_index(drop=True)
        risk = day.pop("risk").to_numpy()
        if model != "risk":
            risk = np.asarray(
                getattr(solution, model)(x.copy(), y.copy(), arrays(day)), dtype=float
            )
        if (
            risk.shape != (len(day),)
            or not np.isfinite(risk).all()
            or ((risk < 0) | (risk > 1)).any()
        ):
            raise ValueError("Проверьте размер и диапазон вероятностей")
        selected = solution.select_orders(day.copy(), risk.copy())
        validate(day, selected)
        late = set(outcomes.loc[mask & (outcomes.late == 1), "order_id"])
        for policy, ids in [("rule", baseline(day)), ("project", selected)]:
            missed = len(late.difference(ids))
            results.append((date, policy, len(ids), missed, 2 * len(ids) + 15 * missed))
    frame = pd.DataFrame(results, columns=["day", "policy", "checks", "missed", "cost"])
    if verbose:
        print(frame.to_string(index=False))
        totals = frame.groupby("policy")[["checks", "missed", "cost"]].sum()
        print(totals)
        print("Экономия", totals.loc["rule", "cost"] - totals.loc["project", "cost"])
    return frame


if __name__ == "__main__":
    import solution

    parser = argparse.ArgumentParser()
    parser.add_argument("--period", choices=["valid", "test"], default="valid")
    parser.add_argument(
        "--model",
        choices=["risk", "stage04", "stage05", "stage06", "stage07", "custom"],
        default="risk",
    )
    args = parser.parse_args()
    evaluate(solution, args.period, args.model)
