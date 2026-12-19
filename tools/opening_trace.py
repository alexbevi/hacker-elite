#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the captured portions of two opening-offer diagnostic reports."""
import argparse
from itertools import zip_longest
import json
from pathlib import Path
import sys

INPUTS = ("provider", "gameplay_sha256", "date", "rank", "initial_random_state", "companies", "computers",
          "financial_banks", "financial_account_order")
OPTIONAL = ("checkpoint_sha256", "opening_seed", "map", "resource_variant")
LANES = {"random": "rng", "random31": "rng", "company_index": "index", "computer_index": "index"}


def integer(value):
    return type(value) is int


def random_state(value):
    if integer(value):
        return 0 <= value < 2**32
    if not isinstance(value, dict) or value.get("algorithm") != "linux-glibc":
        return False
    oldest, words = value.get("oldest"), value.get("words")
    return (integer(oldest) and 0 <= oldest < 31 and isinstance(words, list) and len(words) == 31
            and all(integer(word) and 0 <= word < 2**32 for word in words))


def rows(value, **fields):
    return isinstance(value, list) and all(
        isinstance(row, dict) and all(type(row.get(name)) is kind for name, kind in fields.items())
        for row in value
    )


def account_order(order, banks):
    if banks is None:
        return order is None
    if not rows(order, address=str, account_numbers=list) or len(order) != len(banks):
        return False
    for bank, ordered in zip(banks, order):
        numbers = ordered["account_numbers"]
        if ordered["address"] != bank["address"] or len(numbers) != bank["account_count"]:
            return False
        if any(not integer(number) or not -(2**31) <= number < 2**31 for number in numbers):
            return False
        if len(numbers) != len(set(numbers)):
            return False
    return True


def validate(report):
    if not isinstance(report, dict):
        raise ValueError("report must be an object")
    checks = {
        "provider": lambda value: isinstance(value, str),
        "gameplay_sha256": lambda value: isinstance(value, str),
        "date": integer,
        "rank": integer,
        "initial_random_state": random_state,
        "random_state": random_state,
        "companies": lambda value: rows(value, name=str, type=int),
        "financial_banks": lambda value: value is None or rows(value, address=str, account_count=int),
        "offers": lambda value: rows(value, id=int, type=int, date=int, payment=int, difficulty=int),
        "requests": lambda value: rows(value, operation=str, first=int, second=int, result=int),
    }
    for key, check in checks.items():
        if key not in report or not check(report[key]):
            raise ValueError(f"invalid or missing {key}")
    if "computers" in report and not rows(report["computers"], address=str, name=str, company=str,
                                         type=int, running=bool, targetable=bool):
        raise ValueError("invalid computers")
    if ("financial_account_order" in report
            and not account_order(report["financial_account_order"], report["financial_banks"])):
        raise ValueError("invalid financial_account_order")
    for key in OPTIONAL:
        kind = int if key == "opening_seed" else str
        if key in report and type(report[key]) is not kind:
            raise ValueError(f"invalid {key}")
    lanes = {"rng": [], "index": []}
    for row in report["requests"]:
        operation = row["operation"]
        if operation not in LANES:
            raise ValueError(f"unknown request operation {operation!r}")
        lanes[LANES[operation]].append(row)
    return report, lanes


def load(path):
    try:
        return validate(json.loads(path.read_text(encoding="utf-8")))
    except (OSError, ValueError) as error:
        raise ValueError(f"{path}: {error}") from error


def compare(left, right, left_lanes, right_lanes):
    for key in INPUTS + OPTIONAL:
        if key in left and key in right and left[key] != right[key]:
            if key == "computers":
                for slot, (before, after) in enumerate(zip_longest(left[key], right[key]), 1):
                    if before != after:
                        return {"status": "input-mismatch", "field": key, "slot": slot, "left": before, "right": after,
                                "note": "Computer registration inputs differ before initial offers."}
            return {"status": "input-mismatch", "field": key, "left": left[key], "right": right[key],
                    "note": "Captured inputs differ; no constructor inference is possible."}
    counts = {"rng": 0, "index": 0}
    for index, (before, after) in enumerate(zip_longest(left["requests"], right["requests"]), 1):
        left_lane = LANES[before["operation"]] if before is not None else None
        right_lane = LANES[after["operation"]] if after is not None else None
        if left_lane != right_lane:
            if left_lane is not None and counts[left_lane] >= len(right_lanes[left_lane]):
                return {"status": "prefix-length-mismatch", "lane": left_lane, "index": counts[left_lane] + 1,
                        "left": before, "right": None}
            if right_lane is not None and counts[right_lane] >= len(left_lanes[right_lane]):
                return {"status": "prefix-length-mismatch", "lane": right_lane, "index": counts[right_lane] + 1,
                        "left": None, "right": after}
            return {"status": "order-mismatch", "index": index, "left": before, "right": after}
        counts[left_lane] += 1
        lane_index = counts[left_lane]
        if any(before[key] != after[key] for key in ("operation", "first", "second")):
            return {"status": "request-mismatch", "lane": left_lane, "index": lane_index, "left": before, "right": after}
        if before["result"] != after["result"]:
            return {"status": "result-mismatch", "lane": left_lane, "index": lane_index, "left": before, "right": after}
    for key in ("offers", "random_state"):
        if left[key] != right[key]:
            return {"status": "outcome-mismatch", "field": key, "left": left[key], "right": right[key]}
    result = {"status": "observed-equal", "counts": {lane: len(entries) for lane, entries in left_lanes.items()},
              "note": "Captured observations only; unobserved calls are not compared."}
    if "financial_account_order" not in left or "financial_account_order" not in right:
        result["note"] += " At least one report omitted financial account order."
    if "computers" not in left or "computers" not in right:
        result["note"] += " At least one report omitted computer registration inputs."
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("left", type=Path)
    parser.add_argument("right", type=Path)
    args = parser.parse_args()
    try:
        left, left_lanes = load(args.left)
        right, right_lanes = load(args.right)
        result = compare(left, right, left_lanes, right_lanes)
    except ValueError as error:
        print(json.dumps({"status": "invalid-input", "error": str(error)}))
        return 2
    print(json.dumps(result))
    return 0 if result["status"] == "observed-equal" else 1


if __name__ == "__main__":
    sys.exit(main())
