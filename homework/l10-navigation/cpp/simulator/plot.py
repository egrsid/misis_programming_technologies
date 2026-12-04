import argparse
import json
from pathlib import Path

import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()

    trace = json.loads(args.trace.read_text(encoding="utf-8"))
    figure, (route, commands) = plt.subplots(1, 2, figsize=(9, 4))
    if trace["path"]:
        route.plot(*zip(*trace["path"]), "o--", label="Input path")
    for index, frame in enumerate(trace["frames"]):
        samples = frame["trajectory"]
        if samples:
            route.plot([p["x"] for p in samples], [p["y"] for p in samples], ".-",
                       label=f"Frame {index}")
    route.set(xlabel="x (m)", ylabel="y (m)", title="Path and trajectory")
    route.legend()
    speeds = [frame["speed"] for frame in trace["frames"]]
    commands.step(range(len(speeds)), speeds, where="mid", marker="o")
    commands.set(xlabel="Frame", ylabel="Speed (m/s)", title="Motion command")
    figure.tight_layout()

    if args.output:
        figure.savefig(args.output, dpi=150)
        return

    plt.show()


if __name__ == "__main__":
    main()
