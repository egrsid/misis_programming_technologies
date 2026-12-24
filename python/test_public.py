"""Run the final contract or one elective stage in isolation."""

import argparse

import numpy as np
import pandas as pd
from experiment import DATA, arrays, load, validate


def check(module, stage):
    if stage == "final":
        orders, _ = load()
        for size in (5, 60):
            day = orders.iloc[:size].copy().sample(frac=1, random_state=4)
            risk = day.pop("risk").to_numpy()
            selected = module.select_orders(day.copy(), risk.copy())
            validate(day, selected)
            assert selected == module.select_orders(day.copy(), risk.copy()), (
                "Очередь должна повторяться"
            )
        return
    solve = getattr(module, "stage" + stage)
    if stage == "01":
        np.testing.assert_array_equal(
            solve(np.array([300, 450]), np.array([490, 530])), [[180, 10], [30, 50]]
        )
    elif stage == "02":
        events = pd.DataFrame(
            {
                "order_id": [2, 1, 3],
                "occurred": [475, 460, 481],
                "received": [492, 480, 485],
            }
        )
        np.testing.assert_array_equal(
            solve(np.array([2, 1, 3, 4]), events), [0, 1, 0, 0]
        )
    elif stage == "03":
        pred = solve(
            np.array([[0.0], [1.0], [2.0]]),
            np.array([-3.0, 1.0, 5.0]),
            np.array([[3.0], [0.0]]),
        )
        np.testing.assert_allclose(pred, [9.0, -3.0], atol=1e-6)
    elif stage in ("04", "05", "06", "07"):
        x = np.arange(60.0).reshape(-1, 1)
        p = solve(x, (x[:, 0] >= 30).astype(int), np.array([[0.0], [59.0]]))
        assert isinstance(p, np.ndarray) and p.shape == (2,)
        assert 0 <= p[0] < p[1] <= 1
    elif stage == "08":
        x = np.array([[0.0], [15.0], [31.0], [0.1], [15.1], [31.1]])
        labels = solve(x)
        assert labels.shape == (6,) and len(set(labels)) == 3
        np.testing.assert_array_equal(labels[:3], labels[3:])
    elif stage == "09":
        mask = solve(np.array([[0.0], [1.0], [2.0], [7.0]]), 1.0, 3)
        assert mask.dtype == bool
        np.testing.assert_array_equal(mask, [False, False, False, True])
    elif stage == "10":
        assert solve(np.array([True, False, True]), np.array([True, True, False])) == (
            2,
            1,
            19,
        )


def check_data():
    orders, outcomes = load()
    assert len(orders) == 2520 and orders.order_id.is_unique
    assert orders.day.nunique() == 42 and orders.groupby("day").size().eq(60).all()
    assert orders.risk.between(0, 1).all()
    assert arrays(orders).shape == (2520, 6)
    assert (outcomes.late == (outcomes.delay > 0)).all()
    events = pd.read_csv(DATA / "events.csv")
    assert events[["occurred", "received"]].le(480).all().all()
    assert set(events.order_id) == set(orders.loc[orders.ready == 1, "order_id"])


if __name__ == "__main__":
    import solution

    parser = argparse.ArgumentParser()
    parser.add_argument(
        "stage",
        nargs="?",
        choices=["final", "data"] + [f"{i:02}" for i in range(1, 11)],
        default="final",
    )
    stage = parser.parse_args().stage
    if not __debug__:
        raise SystemExit("Запустите Python без оптимизации")
    if stage in ("data", "final"):
        check_data()
    if stage != "data":
        try:
            check(solution, stage)
        except NotImplementedError:
            name = "select_orders" if stage == "final" else "stage" + stage
            raise SystemExit(
                f"Проверка ещё не пройдена. Заполните {name} в solution.py и повторите запуск."
            ) from None
    print("Открытая проверка пройдена", stage)
