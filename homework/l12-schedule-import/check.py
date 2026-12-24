"""Build one language and verify JSON answers against an NDJSON file."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def build(repo, language, work):
    source = repo / language
    if language == "python":
        return [sys.executable, source / "main.py"]
    if language == "cpp":
        subprocess.run(["cmake", "-S", source, "-B", work], check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["cmake", "--build", work], check=True, stdout=subprocess.DEVNULL)
        return [work / "solution"]
    if language == "go":
        subprocess.run(["go", "build", "-mod=readonly", "-o", work / "solution", "."],
                       cwd=source, env={**os.environ, "GOPROXY": "off", "GOTOOLCHAIN": "local"}, check=True)
        return [work / "solution"]
    if language == "rust":
        subprocess.run(["cargo", "build", "--quiet", "--offline", "--locked", "--target-dir", work],
                       cwd=source, check=True)
        return [work / "debug/solution"]
    subprocess.run(["zig", "build", "--prefix", work / "install", "--cache-dir", work / "cache",
                    "--global-cache-dir", work / "global", "-j1"], cwd=source, check=True)
    return [work / "install/bin/solution"]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("language", choices=["cpp", "python", "go", "rust", "zig"])
    parser.add_argument("--repo", type=Path, default=Path(__file__).parent)
    parser.add_argument("--cases", type=Path, default=Path(__file__).with_name("open.ndjson"))
    opts = parser.parse_args()
    cases = [json.loads(line) for line in opts.cases.read_text().splitlines() if line.strip()]
    with tempfile.TemporaryDirectory() as tmp:
        binary = build(opts.repo.resolve(), opts.language, Path(tmp))
        failed = []
        for case in cases:
            try:
                output = subprocess.run(binary, input=json.dumps(case["input"]), text=True,
                                        capture_output=True, check=True, timeout=4)
                if json.loads(output.stdout) != case["expected"]:
                    failed.append(case["id"])
            except (ValueError, subprocess.SubprocessError):
                failed.append(case["id"])
    print(f"{opts.repo.name} {opts.language}: {len(cases) - len(failed)}/{len(cases)}")
    if failed:
        print("Failed: " + ", ".join(failed))
        raise SystemExit(1)


if __name__ == "__main__":
    main()
