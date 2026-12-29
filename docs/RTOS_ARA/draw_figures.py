#!/usr/bin/env python3
"""Rapor Şekil 3-5 için basılı sayfada okunabilir diyagramlar üretir."""

from __future__ import annotations

from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch

ROOT = Path(__file__).resolve().parent
ASSET = ROOT / "assets"

FIG_WIDTH_IN = 15.6 / 2.54
DPI = 300
FONT = "Calibri"

C_STAGE = "#D6E6F5"
C_STAGE_EDGE = "#1F4E79"
C_UNIT = "#EEF5FB"
C_UNIT_EDGE = "#2E75B6"
C_CTRL = "#E2EFDA"
C_CTRL_EDGE = "#548235"
C_TRAP = "#FCE4D6"
C_TRAP_EDGE = "#C45911"
C_MEM = "#FFF2CC"
C_MEM_EDGE = "#BF8F00"
C_IO = "#E2D5F1"
C_IO_EDGE = "#7030A0"
C_TEXT = "#1A1A1A"
C_ARROW = "#333333"


def setup() -> None:
    plt.rcParams.update(
        {
            "font.family": FONT,
            "font.size": 11,
            "axes.unicode_minus": False,
            "pdf.fonttype": 42,
            "ps.fonttype": 42,
        }
    )


def new_canvas(height_cm: float):
    fig, ax = plt.subplots(figsize=(FIG_WIDTH_IN, height_cm / 2.54), dpi=DPI)
    fig.patch.set_facecolor("white")
    ax.set_xlim(0, 100)
    ax.set_ylim(0, 100)
    ax.axis("off")
    ax.set_facecolor("white")
    return fig, ax


def box(ax, x, y, w, h, text, fc, ec, fontsize=11, weight="regular"):
    ax.add_patch(
        FancyBboxPatch(
            (x, y),
            w,
            h,
            boxstyle="round,pad=0.2,rounding_size=0.7",
            facecolor=fc,
            edgecolor=ec,
            linewidth=1.4,
            mutation_aspect=0.55,
            zorder=3,
        )
    )
    ax.text(
        x + w / 2.0,
        y + h / 2.0,
        text,
        ha="center",
        va="center",
        fontsize=fontsize,
        fontweight=weight,
        color=C_TEXT,
        linespacing=1.2,
        zorder=4,
    )
    return {"x": x, "y": y, "w": w, "h": h}


def cx(b):
    return b["x"] + b["w"] / 2.0


def cy(b):
    return b["y"] + b["h"] / 2.0


def left(b):
    return b["x"]


def right(b):
    return b["x"] + b["w"]


def top(b):
    return b["y"] + b["h"]


def bottom(b):
    return b["y"]


def arrow(ax, x1, y1, x2, y2):
    ax.add_patch(
        FancyArrowPatch(
            (x1, y1),
            (x2, y2),
            arrowstyle="-|>",
            mutation_scale=11,
            linewidth=1.2,
            color=C_ARROW,
            shrinkA=0,
            shrinkB=0,
            zorder=2,
        )
    )


def line(ax, xs, ys):
    ax.plot(xs, ys, color=C_ARROW, linewidth=1.2, solid_capstyle="round", zorder=2)


def arrow_h(ax, a, b):
    arrow(ax, right(a) + 0.25, cy(a), left(b) - 0.25, cy(b))


def arrow_v(ax, a, b):
    if cy(a) > cy(b):
        arrow(ax, cx(a), bottom(a) - 0.2, cx(b), top(b) + 0.2)
    else:
        arrow(ax, cx(a), top(a) + 0.2, cx(b), bottom(b) - 0.2)


def elbow_hv(ax, a, b):
    """Right then vertical then into target."""
    mid_x = (right(a) + left(b)) / 2.0
    line(ax, [right(a) + 0.2, mid_x, mid_x], [cy(a), cy(a), cy(b)])
    arrow(ax, mid_x, cy(b), left(b) - 0.25, cy(b))


def elbow_vh(ax, x1, y1, x2, y2):
    line(ax, [x1, x1, x2], [y1, y2, y2])
    arrow(ax, x2 - 0.8 if x2 > x1 else x2 + 0.8, y2, x2, y2)


def label(ax, x, y, text, size=10, color="#333333", weight="regular"):
    ax.text(x, y, text, ha="center", va="center", fontsize=size, color=color, fontweight=weight, zorder=5)


def save(fig, name: str) -> None:
    path = ASSET / name
    fig.savefig(path, dpi=DPI, bbox_inches="tight", facecolor="white", pad_inches=0.08)
    plt.close(fig)
    print(f"wrote {path}")


def draw_fig3a() -> None:
    fig, ax = new_canvas(9.4)

    pc = box(ax, 1.2, 68, 9.5, 15, "PC", C_STAGE, C_STAGE_EDGE, 11)
    iff = box(ax, 14.2, 65, 21.0, 20, "IF\nKomut getirme", C_STAGE, C_STAGE_EDGE, 11)
    preg1 = box(ax, 38.5, 68, 14.5, 15, "IF / ID-EX", C_MEM, C_MEM_EDGE, 11)
    dec = box(ax, 56.0, 78, 19.0, 13, "Komut çözücü", C_UNIT, C_UNIT_EDGE, 11)
    rf = box(ax, 56.0, 60, 19.0, 13, "Yazmaç öbeği\nx0-x31", C_UNIT, C_UNIT_EDGE, 11)
    alu = box(ax, 79.0, 78, 19.0, 13, "ALU / dallanma", C_UNIT, C_UNIT_EDGE, 11)
    mdu = box(ax, 79.0, 60, 19.0, 13, "M birimi", C_UNIT, C_UNIT_EDGE, 11)
    preg2 = box(ax, 50.5, 15, 24.0, 17, "ID-EX / MEM-WB", C_MEM, C_MEM_EDGE, 11)
    lsu = box(ax, 77.0, 15, 21.5, 17, "LSU / geri yazma", C_STAGE, C_STAGE_EDGE, 11)

    label(ax, 25.0, 90, "Aşama 1", 10.5, C_STAGE_EDGE, "bold")
    label(ax, 77.0, 95.5, "Aşama 2  ·  ID / EX", 10.5, C_UNIT_EDGE, "bold")
    label(ax, 77.0, 36.5, "Aşama 3  ·  MEM / WB", 10.5, C_STAGE_EDGE, "bold")

    arrow_h(ax, pc, iff)
    arrow_h(ax, iff, preg1)
    elbow_hv(ax, preg1, dec)
    elbow_hv(ax, preg1, rf)
    arrow_h(ax, dec, alu)
    arrow_h(ax, rf, mdu)

    # Results drop on the right, then enter MEM-WB from above.
    line(ax, [right(alu) + 1.2, right(alu) + 1.2, cx(preg2)], [cy(alu), 48.5, 48.5])
    line(ax, [right(mdu) + 1.2, right(alu) + 1.2], [cy(mdu), cy(mdu)])
    arrow(ax, cx(preg2), 48.5, cx(preg2), top(preg2) + 0.2)
    arrow_h(ax, preg2, lsu)

    # Write-back returns around the left of MEM-WB into the register file.
    line(ax, [cx(lsu), cx(lsu), 47.0, 47.0], [bottom(lsu) - 0.2, 7.0, 7.0, cy(rf) - 3.0])
    arrow(ax, 47.0, cy(rf) - 3.0, left(rf) - 0.25, cy(rf) - 3.0)
    label(ax, 68.0, 4.6, "geri yazma", 10)

    save(fig, "fig3a_boru_hatti.png")


def draw_fig3b() -> None:
    fig, ax = new_canvas(8.6)

    irq = box(ax, 3.0, 72, 22.0, 16, "SoC kesme\ndenetleyicisi", C_IO, C_IO_EDGE, 11)
    trap = box(ax, 30.0, 72, 18.0, 16, "Trap / MRET", C_TRAP, C_TRAP_EDGE, 11)
    csr = box(ax, 53.0, 72, 21.0, 16, "CSR ve M/U\nZicntr sayaçları", C_TRAP, C_TRAP_EDGE, 11)
    haz = box(ax, 3.0, 38, 22.0, 18, "Hazard birimi\nstall / flush /\nyönlendirme", C_CTRL, C_CTRL_EDGE, 11)
    pipe = box(ax, 30.0, 40, 18.0, 14, "Boru hattı", C_STAGE, C_STAGE_EDGE, 11)
    pmp = box(ax, 53.0, 38, 21.0, 18, "PMP\nerişim denetimi", C_CTRL, C_CTRL_EDGE, 11)
    bus = box(ax, 78.5, 38, 18.5, 18, "Bus master", C_MEM, C_MEM_EDGE, 11)
    mem = box(ax, 76.25, 8, 23.0, 18, "Sistem veri yolu\nRAM ve MMIO", C_MEM, C_MEM_EDGE, 11)

    arrow_h(ax, irq, trap)
    arrow_h(ax, trap, csr)
    arrow_v(ax, trap, pipe)
    arrow_h(ax, haz, pipe)
    arrow_h(ax, pipe, pmp)
    arrow_h(ax, pmp, bus)
    arrow_v(ax, bus, mem)
    arrow_v(ax, csr, pmp)

    label(ax, 16.5, 64, "stall / flush", 10)
    arrow(ax, cx(haz), top(haz) + 0.2, cx(trap) - 4.0, bottom(trap) - 0.2)
    label(ax, 68.5, 64, "M/U, PMP", 10)

    save(fig, "fig3b_denetim.png")


def draw_fig4() -> None:
    fig, ax = new_canvas(10.2)

    trig = box(ax, 2.0, 64, 22.0, 26, "Tetikleyiciler\n\nTimer tick\nIRQ / ECALL\nPMP fault", C_IO, C_IO_EDGE, 11)
    saveb = box(ax, 28.0, 68, 20.0, 18, "Bağlam kaydet\nx1-x31, mepc,\nmstatus", C_TRAP, C_TRAP_EDGE, 11)
    sched = box(ax, 52.0, 68, 20.0, 18, "Zamanlayıcı\nhazır görev seç", C_CTRL, C_CTRL_EDGE, 11)
    rest = box(ax, 76.0, 64, 22.0, 26, "Geri yükle\n\nPMP yükle\nBağlam yükle\nMRET", C_TRAP, C_TRAP_EDGE, 11)

    arrow_h(ax, trig, saveb)
    arrow_h(ax, saveb, sched)
    arrow_h(ax, sched, rest)

    blocked = box(ax, 4.0, 16, 21.0, 16, "Bloklu\nolay bekler", C_UNIT, C_UNIT_EDGE, 11)
    ready = box(ax, 40.5, 16, 21.0, 16, "Hazır\nkuyruk", C_UNIT, C_UNIT_EDGE, 11)
    running = box(ax, 74.0, 16, 21.0, 16, "Çalışıyor", C_STAGE, C_STAGE_EDGE, 11)

    label(ax, 50, 48.5, "Görev durumları", 11.5, C_STAGE_EDGE, "bold")
    arrow_h(ax, blocked, ready)
    arrow_h(ax, ready, running)
    label(ax, (right(blocked) + left(ready)) / 2.0, cy(blocked) + 4.0, "olay / tick", 10)
    label(ax, (right(ready) + left(running)) / 2.0, cy(ready) + 4.0, "seçim", 10)

    # Running -> Ready on interrupt / time slice.
    line(ax, [cx(running), cx(running), cx(ready)], [top(running) + 0.2, 38.0, 38.0])
    arrow(ax, cx(ready), 38.0, cx(ready), top(ready) + 0.2)
    label(ax, (cx(running) + cx(ready)) / 2.0, 40.6, "kesme / dilim", 10)

    # Running -> Blocked when waiting.
    line(ax, [cx(running), cx(running), cx(blocked)], [bottom(running) - 0.2, 8.5, 8.5])
    arrow(ax, cx(blocked), 8.5, cx(blocked), bottom(blocked) - 0.2)
    label(ax, (cx(running) + cx(blocked)) / 2.0, 5.6, "veri / olay bekleme", 10)

    arrow(ax, cx(saveb), bottom(saveb) - 0.2, cx(ready), top(ready) + 0.2)
    arrow(ax, cx(sched), bottom(sched) - 0.2, cx(running), top(running) + 0.2)

    save(fig, "fig4_rtos_akis.png")


def draw_fig5() -> None:
    fig, ax = new_canvas(10.6)

    enc = box(ax, 2.0, 72, 16.5, 16, "Pololu 37D\nEncoder A/B", C_IO, C_IO_EDGE, 11)
    imu = box(ax, 2.0, 46, 16.5, 16, "BNO055 IMU", C_IO, C_IO_EDGE, 11)

    gpio = box(ax, 22.5, 74, 16.5, 14, "GPIO", C_MEM, C_MEM_EDGE, 11)
    uart1 = box(ax, 22.5, 48, 16.5, 14, "UART-1 RX", C_MEM, C_MEM_EDGE, 11)
    timer = box(ax, 22.5, 24, 16.5, 14, "Timer tick", C_MEM, C_MEM_EDGE, 11)
    intc = box(ax, 22.5, 5.0, 16.5, 13, "Kesme\ndenetleyicisi", C_MEM, C_MEM_EDGE, 11)

    isr_e = box(ax, 43.0, 72, 17.0, 16, "GPIO ISR", C_CTRL, C_CTRL_EDGE, 11)
    isr_i = box(ax, 43.0, 46, 17.0, 16, "UART-1 ISR", C_CTRL, C_CTRL_EDGE, 11)
    buf = box(ax, 43.0, 16, 17.0, 18, "Ring buffer", C_CTRL, C_CTRL_EDGE, 11)

    odo = box(ax, 64.0, 58, 16.5, 18, "Odometri", C_STAGE, C_STAGE_EDGE, 11)
    pkt = box(ax, 64.0, 28, 16.5, 16, "Telemetri\npaketi", C_STAGE, C_STAGE_EDGE, 11)

    uart2 = box(ax, 84.5, 58, 13.5, 16, "UART-2 TX", C_TRAP, C_TRAP_EDGE, 11)
    pc = box(ax, 84.5, 28, 13.5, 16, "Alıcı\nbilgisayar", C_TRAP, C_TRAP_EDGE, 11)

    label(ax, 10.2, 93, "Sensör", 11, C_IO_EDGE, "bold")
    label(ax, 30.7, 93, "FPGA", 11, C_MEM_EDGE, "bold")
    label(ax, 51.5, 93, "Sürücü", 11, C_CTRL_EDGE, "bold")
    label(ax, 72.2, 93, "Uygulama", 11, C_STAGE_EDGE, "bold")
    label(ax, 91.2, 93, "Çıkış", 11, C_TRAP_EDGE, "bold")

    arrow_h(ax, enc, gpio)
    arrow_h(ax, imu, uart1)
    arrow_h(ax, gpio, isr_e)
    arrow_h(ax, uart1, isr_i)

    # Peripheral IRQs into the interrupt controller, routed on the left of the FPGA column.
    line(ax, [left(gpio) - 1.2, left(gpio) - 1.2], [cy(gpio), cy(intc)])
    line(ax, [left(uart1) - 1.2, left(gpio) - 1.2], [cy(uart1), cy(uart1)])
    line(ax, [left(timer) - 1.2, left(gpio) - 1.2], [cy(timer), cy(timer)])
    arrow(ax, left(gpio) - 1.2, cy(intc), left(intc) - 0.2, cy(intc))

    arrow_v(ax, isr_e, buf)
    arrow(ax, cx(isr_i), bottom(isr_i) - 0.2, cx(buf), top(buf) + 0.2)
    arrow(ax, right(timer) + 0.25, cy(timer), left(buf) - 0.25, cy(buf))
    line(ax, [right(buf) + 0.25, 62.0, 62.0], [cy(buf), cy(buf), cy(odo)])
    arrow(ax, 62.0, cy(odo), left(odo) - 0.25, cy(odo))
    arrow_v(ax, odo, pkt)
    line(ax, [right(pkt) + 0.25, 82.3, 82.3], [cy(pkt), cy(pkt), cy(uart2)])
    arrow(ax, 82.3, cy(uart2), left(uart2) - 0.25, cy(uart2))
    arrow_v(ax, uart2, pc)

    save(fig, "fig5_veri_akisi.png")


def main() -> None:
    setup()
    draw_fig3a()
    draw_fig3b()
    draw_fig4()
    draw_fig5()


if __name__ == "__main__":
    main()
