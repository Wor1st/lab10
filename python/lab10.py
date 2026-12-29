"""Файлы, CSV и журналы: задания лабораторной работы 10."""

from __future__ import annotations

import argparse
import csv
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path
from typing import TextIO


ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data"
LOG_PATTERN = re.compile(
    r"^(?P<date>\d{4}-\d{2}-\d{2})\s+"
    r"(?P<time>\d{2}:\d{2}:\d{2})\s+"
    r"\[(?P<level>[A-Za-z]+)]\s+"
    r"(?P<ip>(?:25[0-5]|2[0-4]\d|1\d\d|[1-9]?\d)"
    r"(?:\.(?:25[0-5]|2[0-4]\d|1\d\d|[1-9]?\d)){3})\s+-\s+"
    r"(?P<message>.*)$"
)


def filter_errors(source: Path, destination: Path | None = None) -> int:
    """Print every source line containing ERROR; optionally save matching lines."""
    matches: list[str] = []
    try:
        with source.open("r", encoding="utf-8") as file:
            matches = [line.rstrip("\r\n") for line in file if "ERROR" in line]
    except OSError as error:
        print(f"Не удалось прочитать {source}: {error}", file=sys.stderr)
        return 1

    for line in matches:
        print(line)
    if destination is not None:
        try:
            destination.parent.mkdir(parents=True, exist_ok=True)
            with destination.open("w", encoding="utf-8", newline="") as file:
                file.writelines(f"{line}\n" for line in matches)
        except OSError as error:
            print(f"Не удалось записать {destination}: {error}", file=sys.stderr)
            return 1
    print(f"Строк ERROR: {len(matches)}")
    return 0


def read_numbers(source: Path) -> tuple[list[float], int]:
    values: list[float] = []
    skipped = 0
    with source.open("r", encoding="utf-8") as file:
        for line_number, line in enumerate(file, start=1):
            value = line.strip()
            if not value:
                continue
            try:
                values.append(float(value))
            except ValueError:
                skipped += 1
                print(f"Пропущена некорректная строка {line_number}: {value}")
    return values, skipped


def number_statistics(source: Path, destination: Path | None = None) -> int:
    try:
        values, _ = read_numbers(source)
    except OSError as error:
        print(f"Не удалось прочитать {source}: {error}", file=sys.stderr)
        return 1
    if not values:
        print("В файле нет корректных чисел.", file=sys.stderr)
        return 1

    total = sum(values)
    lines = [
        f"Количество чисел: {len(values)}",
        f"Сумма: {total:g}",
        f"Среднее: {total / len(values):g}",
        f"Максимум: {max(values):g}",
    ]
    print("\n".join(lines))
    if destination is not None:
        try:
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text("\n".join(lines) + "\n", encoding="utf-8")
        except OSError as error:
            print(f"Не удалось записать {destination}: {error}", file=sys.stderr)
            return 1
    return 0


def read_grades(source: Path) -> tuple[dict[str, list[int]], int]:
    grades: dict[str, list[int]] = defaultdict(list)
    total = 0
    with source.open("r", encoding="utf-8-sig", newline="") as file:
        reader = csv.DictReader(file)
        required = {"ФИО", "Предмет", "Оценка"}
        if not reader.fieldnames or not required.issubset(reader.fieldnames):
            raise ValueError("CSV должен содержать столбцы ФИО, Предмет, Оценка")
        for row_number, row in enumerate(reader, start=2):
            name = (row.get("ФИО") or "").strip()
            raw_grade = (row.get("Оценка") or "").strip()
            try:
                grade = int(raw_grade)
            except ValueError as error:
                raise ValueError(f"строка {row_number}: оценка должна быть целым числом") from error
            if not name or not 2 <= grade <= 5:
                raise ValueError(f"строка {row_number}: пустое ФИО или оценка вне диапазона 2–5")
            grades[name].append(grade)
            total += 1
    if total == 0:
        raise ValueError("CSV не содержит оценок")
    return grades, total


def analyze_grades(source: Path) -> int:
    try:
        grades, total = read_grades(source)
    except (OSError, ValueError) as error:
        print(f"Ошибка обработки CSV: {error}", file=sys.stderr)
        return 1

    group_average = sum(sum(items) for items in grades.values()) / total
    print(f"Средний балл группы: {group_average:.2f}")
    print("Средний балл студентов:")
    for name in sorted(grades):
        average = sum(grades[name]) / len(grades[name])
        print(f"  {name}: {average:.2f}")
    excellent = [name for name, items in sorted(grades.items()) if all(mark == 5 for mark in items)]
    print("Отличники (все оценки — 5):")
    print("  " + (", ".join(excellent) if excellent else "нет"))
    return 0


def analyze_logs(source: Path, destination: Path) -> int:
    levels: Counter[str] = Counter()
    error_ips: Counter[str] = Counter()
    unique_ips: set[str] = set()
    total = malformed = 0
    try:
        with source.open("r", encoding="utf-8") as file:
            for line in file:
                match = LOG_PATTERN.fullmatch(line.rstrip("\r\n"))
                if match is None:
                    malformed += 1
                    continue
                entry = match.groupdict()
                total += 1
                levels[entry["level"].upper()] += 1
                unique_ips.add(entry["ip"])
                if entry["level"].upper() == "ERROR":
                    error_ips[entry["ip"]] += 1
    except OSError as error:
        print(f"Не удалось прочитать {source}: {error}", file=sys.stderr)
        return 1

    lines = [f"Всего корректных записей: {total}", "Записи по уровням:"]
    lines.extend(f"  {level}: {count}" for level, count in sorted(levels.items()))
    lines.extend([f"Уникальных IP-адресов: {len(unique_ips)}", f"Некорректных строк пропущено: {malformed}"])
    if error_ips:
        worst_ip, count = sorted(error_ips.items(), key=lambda item: (-item[1], item[0]))[0]
        lines.append(f"Наибольшее число ERROR: {worst_ip} ({count})")
    else:
        lines.append("ERROR-записей нет.")

    report = "\n".join(lines) + "\n"
    print(report, end="")
    try:
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(report, encoding="utf-8")
    except OSError as error:
        print(f"Не удалось записать {destination}: {error}", file=sys.stderr)
        return 1
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Файлы, CSV и логи (лабораторная работа 10)")
    commands = parser.add_subparsers(dest="command", required=True)

    error_parser = commands.add_parser("filter-errors", help="вывести строки лога с ERROR")
    error_parser.add_argument("source", nargs="?", type=Path, default=DATA / "app.log")
    error_parser.add_argument("destination", nargs="?", type=Path)

    numbers_parser = commands.add_parser("numbers", help="посчитать сумму, среднее и максимум")
    numbers_parser.add_argument("source", nargs="?", type=Path, default=DATA / "numbers.txt")
    numbers_parser.add_argument("destination", nargs="?", type=Path)

    grades_parser = commands.add_parser("grades", help="посчитать средний балл и найти отличников")
    grades_parser.add_argument("source", nargs="?", type=Path, default=DATA / "grades.csv")

    logs_parser = commands.add_parser("analyze-logs", help="сформировать статистику app.log")
    logs_parser.add_argument("source", nargs="?", type=Path, default=DATA / "app.log")
    logs_parser.add_argument("destination", nargs="?", type=Path, default=ROOT / "output" / "report.txt")
    return parser


def main() -> int:
    args = build_parser().parse_args()
    if args.command == "filter-errors":
        return filter_errors(args.source, args.destination)
    if args.command == "numbers":
        return number_statistics(args.source, args.destination)
    if args.command == "grades":
        return analyze_grades(args.source)
    if args.command == "analyze-logs":
        return analyze_logs(args.source, args.destination)
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
