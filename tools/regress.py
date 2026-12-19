#!/usr/bin/env python3
"""SV-Lite Phase 3 regression runner for SystemC testbench binaries."""

from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import re
import subprocess
import sys
import time
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Any

ERROR_RE = re.compile(r"\berrors\s*=\s*(\d+)", re.IGNORECASE)


def parse_args() -> argparse.Namespace:
    repo_root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description="Run multi-seed SV-Lite regressions.")
    parser.add_argument(
        "--binary",
        type=Path,
        default=repo_root / "build" / "tb_fifo_layered",
        help="Path to compiled SystemC testbench binary.",
    )
    parser.add_argument(
        "--seeds",
        type=int,
        nargs="+",
        default=[1, 2, 3, 4, 5],
        help="Seed values to sweep.",
    )
    parser.add_argument(
        "--runs-dir",
        type=Path,
        default=repo_root / "runs",
        help="Directory where timestamped regression artifacts are stored.",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=30.0,
        help="Per-run timeout in seconds.",
    )
    parser.add_argument(
        "--seed-env",
        default="SV_LITE_SEED",
        help="Environment variable name used to pass the seed (if binary reads it).",
    )
    return parser.parse_args()


def extract_error_count(output: str) -> int | None:
    matches = ERROR_RE.findall(output)
    if not matches:
        return None
    return sum(int(m) for m in matches)


def run_single_seed(
    binary: Path,
    seed: int,
    run_dir: Path,
    timeout: float,
    seed_env: str,
) -> dict[str, Any]:
    seed_dir = run_dir / f"seed_{seed}"
    seed_dir.mkdir(parents=True, exist_ok=True)
    stdout_path = seed_dir / "stdout.log"
    stderr_path = seed_dir / "stderr.log"

    env = os.environ.copy()
    env[seed_env] = str(seed)

    start = time.monotonic()
    timed_out = False
    try:
        proc = subprocess.run(
            [str(binary), f"--seed={seed}"],
            cwd=str(binary.parent.parent),
            env=env,
            capture_output=True,
            text=True,
            timeout=timeout,
        )
        returncode = proc.returncode
        stdout = proc.stdout
        stderr = proc.stderr
    except subprocess.TimeoutExpired as exc:
        timed_out = True
        returncode = 124
        stdout = (exc.stdout or "") if isinstance(exc.stdout, str) else ""
        stderr = (exc.stderr or "") if isinstance(exc.stderr, str) else ""
        stderr += f"\n[regress.py] Timed out after {timeout}s\n"

    duration_s = round(time.monotonic() - start, 4)
    stdout_path.write_text(stdout, encoding="utf-8")
    stderr_path.write_text(stderr, encoding="utf-8")

    combined = f"{stdout}\n{stderr}"
    parsed_errors = extract_error_count(combined)
    passed = (
        not timed_out
        and returncode == 0
        and (parsed_errors is None or parsed_errors == 0)
    )

    return {
        "seed": seed,
        "passed": passed,
        "timed_out": timed_out,
        "returncode": returncode,
        "parsed_errors": parsed_errors,
        "duration_s": duration_s,
        "stdout_log": str(stdout_path.relative_to(run_dir.parent)),
        "stderr_log": str(stderr_path.relative_to(run_dir.parent)),
    }


def write_junit_xml(path: Path, suite_name: str, results: list[dict[str, Any]]) -> None:
    total_time = sum(r["duration_s"] for r in results)
    failures = sum(1 for r in results if not r["passed"])

    suite = ET.Element(
        "testsuite",
        attrib={
            "name": suite_name,
            "tests": str(len(results)),
            "failures": str(failures),
            "time": f"{total_time:.4f}",
        },
    )

    for r in results:
        case = ET.SubElement(
            suite,
            "testcase",
            attrib={
                "classname": suite_name,
                "name": f"seed_{r['seed']}",
                "time": f"{r['duration_s']:.4f}",
            },
        )
        if not r["passed"]:
            msg = (
                f"returncode={r['returncode']} timed_out={r['timed_out']} "
                f"parsed_errors={r['parsed_errors']} see {r['stderr_log']}"
            )
            failure = ET.SubElement(case, "failure", attrib={"message": msg})
            failure.text = msg

    tree = ET.ElementTree(suite)
    ET.indent(tree, space="  ")
    tree.write(path, encoding="utf-8", xml_declaration=True)


def update_latest_link(runs_dir: Path, run_dir: Path) -> None:
    latest = runs_dir / "latest"
    try:
        if latest.is_symlink() or latest.exists():
            latest.unlink()
        latest.symlink_to(run_dir.name)
    except OSError:
        pass


def main() -> int:
    args = parse_args()
    binary = args.binary.resolve()
    if not binary.is_file():
        print(f"[regress.py] Binary not found: {binary}", file=sys.stderr)
        return 2

    timestamp = dt.datetime.now(dt.timezone.utc).strftime("%Y%m%dT%H%M%SZ")
    run_dir = args.runs_dir.resolve() / timestamp
    run_dir.mkdir(parents=True, exist_ok=True)

    results = [
        run_single_seed(binary, seed, run_dir, args.timeout, args.seed_env)
        for seed in args.seeds
    ]

    passed_count = sum(1 for r in results if r["passed"])
    failed_count = len(results) - passed_count
    summary = {
        "timestamp_utc": timestamp,
        "binary": str(binary),
        "total": len(results),
        "passed": passed_count,
        "failed": failed_count,
        "results": results,
    }

    summary_path = run_dir / "summary.json"
    junit_path = run_dir / "junit.xml"
    summary_path.write_text(json.dumps(summary, indent=2), encoding="utf-8")
    write_junit_xml(junit_path, binary.name, results)
    update_latest_link(args.runs_dir.resolve(), run_dir)

    for r in results:
        status = "PASS" if r["passed"] else "FAIL"
        print(
            f"[{status}] seed={r['seed']} rc={r['returncode']} "
            f"errors={r['parsed_errors']} time={r['duration_s']}s"
        )

    print(
        f"Summary: {passed_count}/{len(results)} passed | "
        f"JSON: {summary_path} | JUnit: {junit_path}"
    )
    return 0 if failed_count == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())