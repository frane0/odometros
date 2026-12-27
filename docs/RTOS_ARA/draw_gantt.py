#!/usr/bin/env python3
"""Rapor için basılı sayfada okunabilir Gantt çizelgesi üretir."""

from __future__ import annotations

import csv
import re
from datetime import datetime, timedelta
from pathlib import Path

import matplotlib.dates as mdates
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent
CSV_PATH = ROOT / "assets" / "gantt_gorevler.csv"
OUT_PATH = ROOT / "assets" / "gantt_zaman_cizelgesi.png"

# A4 metin genişliği: 21.0 - 2.7 - 2.7 = 15.6 cm
FIG_WIDTH_IN = 15.6 / 2.54
FIG_HEIGHT_IN = 12.2 / 2.54
DPI = 300

GROUP_COLORS = {
    1: ("#1F4E79", "#5B9BD5"),
    10: ("#548235", "#70AD47"),
    15: ("#C45911", "#ED7D31"),
}

MONTHS_TR = {
    9: "Eylül",
    10: "Ekim",
    11: "Kasım",
    12: "Aralık",
}


def parse_date(value: str) -> datetime:
    return datetime.strptime(value, "%Y-%m-%d")


def load_tasks(path: Path) -> list[dict]:
    tasks = []
    current_group = None
    with path.open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            level = int(row["Outline Level"])
            task_id = int(row["ID"])
            if level == 1:
                current_group = task_id
            pred = (row.get("Predecessors") or "").strip()
            pred_id = None
            if pred:
                match = re.match(r"(\d+)", pred)
                pred_id = int(match.group(1)) if match else None
            tasks.append(
                {
                    "level": level,
                    "id": task_id,
                    "name": row["Name"].strip(),
                    "start": parse_date(row["Start"]),
                    "finish": parse_date(row["Finish"]),
                    "pred_id": pred_id,
                    "group": current_group,
                }
            )
    return tasks


def group_color(task: dict) -> str:
    parent, child = GROUP_COLORS[task["group"]]
    return parent if task["level"] == 1 else child


def main() -> None:
    tasks = load_tasks(CSV_PATH)
    n = len(tasks)
    id_to_row = {task["id"]: idx for idx, task in enumerate(tasks)}

    plt.rcParams.update(
        {
            "font.family": "Calibri",
            "font.size": 10,
            "axes.unicode_minus": False,
            "pdf.fonttype": 42,
            "ps.fonttype": 42,
        }
    )

    fig, ax = plt.subplots(figsize=(FIG_WIDTH_IN, FIG_HEIGHT_IN), dpi=DPI)
    fig.patch.set_facecolor("white")
    ax.set_facecolor("white")

    t_min = datetime(2026, 10, 1)
    t_max = datetime(2026, 12, 31)

    for idx, task in enumerate(tasks):
        y = n - 1 - idx
        start = task["start"]
        end = task["finish"] + timedelta(days=1)
        left = mdates.date2num(start)
        width = mdates.date2num(end) - left
        height = 0.62 if task["level"] == 1 else 0.46
        ax.barh(
            y,
            width,
            left=left,
            height=height,
            color=group_color(task),
            edgecolor="none",
            zorder=3,
            align="center",
        )

    for task in tasks:
        if not task["pred_id"] or task["pred_id"] not in id_to_row:
            continue
        pred = tasks[id_to_row[task["pred_id"]]]
        y_from = n - 1 - id_to_row[pred["id"]]
        y_to = n - 1 - id_to_row[task["id"]]
        x_from = mdates.date2num(pred["finish"] + timedelta(days=1))
        x_to = mdates.date2num(task["start"])
        elbow_x = max(x_from, x_to) + 1.2
        ax.plot(
            [x_from, elbow_x, elbow_x, x_to],
            [y_from, y_from, y_to, y_to],
            color="#333333",
            linewidth=1.15,
            solid_capstyle="round",
            zorder=5,
        )
        approach = 0.55 if x_to <= elbow_x else -0.55
        ax.annotate(
            "",
            xy=(x_to, y_to),
            xytext=(x_to + approach, y_to),
            arrowprops={"arrowstyle": "-|>", "color": "#333333", "lw": 1.15},
            zorder=6,
        )

    ax.set_xlim(mdates.date2num(t_min), mdates.date2num(t_max))
    ax.set_ylim(-0.65, n + 0.55)
    ax.set_yticks(range(n))
    labels = []
    for task in reversed(tasks):
        labels.append(task["name"] if task["level"] == 1 else "    " + task["name"])
    ax.set_yticklabels(labels)
    for tick, task in zip(ax.get_yticklabels(), reversed(tasks)):
        tick.set_fontsize(10.5 if task["level"] == 1 else 10)
        tick.set_fontweight("bold" if task["level"] == 1 else "regular")
        tick.set_color("#1A1A1A")

    ax.xaxis.set_major_locator(mdates.WeekdayLocator(byweekday=mdates.MO))
    ax.xaxis.set_major_formatter(mdates.DateFormatter("%d"))
    ax.tick_params(axis="x", labelsize=9, pad=2, length=3.5, colors="#333333")
    ax.tick_params(axis="y", length=0, pad=6)

    month_starts = [
        datetime(2026, 10, 1),
        datetime(2026, 11, 1),
        datetime(2026, 12, 1),
    ]
    for month_start in month_starts:
        ax.axvline(mdates.date2num(month_start), color="#B0B0B0", linewidth=0.8, zorder=1)
        next_month = datetime(2026, month_start.month + 1, 1) if month_start.month < 12 else t_max
        mid = month_start + (next_month - month_start) / 2
        ax.text(
            mdates.date2num(mid),
            n + 0.18,
            f"{MONTHS_TR[month_start.month]} 2026",
            ha="center",
            va="bottom",
            fontsize=11,
            fontweight="bold",
            color="#1A1A1A",
            clip_on=False,
        )

    ax.grid(axis="x", color="#E2E2E2", linewidth=0.7, zorder=0)
    ax.grid(axis="y", color="#F0F0F0", linewidth=0.6, zorder=0)
    for spine in ("top", "right", "left"):
        ax.spines[spine].set_visible(False)
    ax.spines["bottom"].set_color("#888888")

    fig.tight_layout(rect=(0.0, 0.02, 1.0, 0.98))
    fig.savefig(OUT_PATH, dpi=DPI, bbox_inches="tight", facecolor="white")
    plt.close(fig)
    print(f"wrote {OUT_PATH}")


if __name__ == "__main__":
    main()
