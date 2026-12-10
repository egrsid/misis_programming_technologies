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
    if trace.get("path"):
        route.plot(*zip(*trace["path"]), "o--", label="Input path")
    paths_by_client = {}
    speeds_by_client = {}
    for index, frame in enumerate(trace["frames"]):
        client = frame.get("client")
        label = f"Frame {index}"
        if client is not None:
            speeds_by_client.setdefault(client, []).append((index, frame["speed"]))
            path = frame["path"]
            if path and path != paths_by_client.get(client):
                route.plot(*zip(*path), "o--", label=f"{client} input, frame {index}")
            paths_by_client[client] = path
            label = f"{client}, frame {index}"

        samples = frame["trajectory"]
        if samples:
            route.plot([p["x"] for p in samples], [p["y"] for p in samples], ".-",
                       label=label)
    route.set(xlabel="x (m)", ylabel="y (m)", title="Path and trajectory")
    if route.lines:
        route.legend()

    if speeds_by_client:
        for client, events in speeds_by_client.items():
            indices, speeds = zip(*events)
            commands.step(indices, speeds, where="post", marker="o", label=client)
        commands.legend()
    else:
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
