"""Самостоятельные задания лабораторной 10, Python."""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from lab10 import DATA, ROOT, analyze_logs, filter_errors, number_statistics, read_grades


def append_notes(source: Path) -> int:
    print("Введите строки заметок. Пустая строка завершает ввод.")
    new_lines: list[str] = []
    while True:
        try:
            line = input("> ")
        except EOFError:
            break
        if not line:
            break
        new_lines.append(line)
    try:
        source.parent.mkdir(parents=True, exist_ok=True)
        with source.open("a", encoding="utf-8") as file:
            for line in new_lines:
                file.write(line + "\n")
        print(f"\nСодержимое {source}:")
        with source.open("r", encoding="utf-8") as file:
            print(file.read(), end="")
    except OSError as error:
        print(f"Не удалось обработать {source}: {error}", file=sys.stderr)
        return 1
    return 0


def student_averages(source: Path) -> int:
    try:
        grades, _ = read_grades(source)
    except (OSError, ValueError) as error:
        print(f"Ошибка обработки CSV: {error}", file=sys.stderr)
        return 1
    for name in sorted(grades):
        values = grades[name]
        print(f"{name}: {sum(values) / len(values):.2f}")
    return 0


def todo(source: Path, action: str, text: str | None) -> int:
    try:
        source.parent.mkdir(parents=True, exist_ok=True)
        tasks = source.read_text(encoding="utf-8").splitlines() if source.exists() else []
        if action == "add":
            if not text or not text.strip():
                print("Укажите текст задачи.", file=sys.stderr)
                return 2
            tasks.append(f"[ ] {text.strip()}")
        elif action == "done":
            try:
                index = int(text or "") - 1
            except ValueError:
                print("Укажите номер задачи.", file=sys.stderr)
                return 2
            if not 0 <= index < len(tasks):
                print("Задача с таким номером не найдена.", file=sys.stderr)
                return 2
            if tasks[index].startswith("[ ] "):
                tasks[index] = "[X] " + tasks[index][4:]
        elif action != "list":
            return 2

        if action != "list":
            source.write_text("\n".join(tasks) + ("\n" if tasks else ""), encoding="utf-8")
        if tasks:
            for index, task in enumerate(tasks, start=1):
                print(f"{index}. {task}")
        else:
            print("Список задач пуст.")
    except OSError as error:
        print(f"Не удалось обработать {source}: {error}", file=sys.stderr)
        return 1
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Самостоятельные задания лабораторной 10")
    commands = parser.add_subparsers(dest="command", required=True)

    notes_parser = commands.add_parser("notes", help="добавлять строки в notes.txt и читать файл")
    notes_parser.add_argument("file", nargs="?", type=Path, default=DATA / "notes.txt")

    numbers_parser = commands.add_parser("numbers", help="сохранить сумму и среднее в result.txt")
    numbers_parser.add_argument("file", nargs="?", type=Path, default=DATA / "numbers.txt")

    grades_parser = commands.add_parser("student-averages", help="средний балл каждого студента")
    grades_parser.add_argument("file", nargs="?", type=Path, default=DATA / "grades.csv")

    filter_parser = commands.add_parser("filter-log", help="записать строки ERROR в отдельный файл")
    filter_parser.add_argument("file", nargs="?", type=Path, default=DATA / "app.log")
    filter_parser.add_argument("output", nargs="?", type=Path, default=ROOT / "output" / "errors.log")

    logs_parser = commands.add_parser("analyze-logs", help="посчитать уровни и IP-адреса")
    logs_parser.add_argument("file", nargs="?", type=Path, default=DATA / "app.log")
    logs_parser.add_argument("output", nargs="?", type=Path, default=ROOT / "output" / "report.txt")

    todo_parser = commands.add_parser("todo", help="добавить, отметить или показать задачу")
    todo_parser.add_argument("action", choices=["add", "done", "list"])
    todo_parser.add_argument("text", nargs="?")
    todo_parser.add_argument("--file", type=Path, default=DATA / "tasks.txt")

    safe_parser = commands.add_parser("safe-read", help="безопасно прочитать файл")
    safe_parser.add_argument("file", type=Path)
    return parser


def main() -> int:
    args = build_parser().parse_args()
    if args.command == "notes":
        return append_notes(args.file)
    if args.command == "numbers":
        return number_statistics(args.file, ROOT / "output" / "result.txt")
    if args.command == "student-averages":
        return student_averages(args.file)
    if args.command == "filter-log":
        return filter_errors(args.file, args.output)
    if args.command == "analyze-logs":
        return analyze_logs(args.file, args.output)
    if args.command == "todo":
        return todo(args.file, args.action, args.text)
    if args.command == "safe-read":
        try:
            with args.file.open("r", encoding="utf-8") as file:
                content = file.read()
        except (FileNotFoundError, PermissionError, OSError):
            print(f"Файл {args.file} недоступен для чтения.")
            return 0
        print(content, end="" if content.endswith("\n") or not content else "\n")
        return 0
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
