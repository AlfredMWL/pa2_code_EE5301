#!/usr/bin/env python3
"""Visualize FastPlace Phase 2 text outputs."""

import html
import sys
from pathlib import Path

from png_renderer import Canvas


PNG_WIDTH = 1600
PNG_HEIGHT = 900


def read_placement(filename):
    points = {}
    with filename.open(encoding="utf-8") as source:
        for line in source:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            name, x, y, kind = line.split()
            points[name] = (float(x), float(y), kind)
    if not points:
        raise ValueError(f"No placement points in {filename}")
    return points


def read_wirelengths(filename):
    values = []
    with filename.open(encoding="utf-8") as source:
        for line in source:
            if line.startswith("Before spreading:"):
                values.append(("before", float(line.split(":", 1)[1])))
            elif line.startswith("After iteration"):
                label, value = line.rsplit(":", 1)
                values.append((label.removeprefix("After "), float(value)))
    if not values:
        raise ValueError(f"No wirelength data in {filename}")
    return values


def read_nets(filename):
    nets = []
    with filename.open(encoding="utf-8") as source:
        lines = [line.strip() for line in source if line.strip()]
    for line in lines[5:]:
        fields = line.split()
        if len(fields) >= 2 and fields[1] == "s":
            nets.append([fields[0]])
        elif nets:
            nets[-1].append(fields[0])
    return nets


def svg_points(filename, points, nets, title):
    xs = [point[0] for point in points.values()]
    ys = [point[1] for point in points.values()]
    min_x, max_x = min(xs), max(xs)
    min_y, max_y = min(ys), max(ys)
    span_x = max(max_x - min_x, 1.0)
    span_y = max(max_y - min_y, 1.0)
    width, height = 1200, 900
    margin = 90
    scale = min((width - 2 * margin) / span_x,
                (height - 2 * margin) / span_y)
    plot_width = span_x * scale
    plot_height = span_y * scale
    left = (width - plot_width) / 2
    bottom = (height + plot_height) / 2

    def position(x, y):
        return (left + (x - min_x) * scale,
                bottom - (y - min_y) * scale)

    lines = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" '
        f'height="{height}" viewBox="0 0 {width} {height}">',
        '<rect width="100%" height="100%" fill="white"/>',
        f'<text x="{width / 2}" y="42" text-anchor="middle" '
        f'font-family="sans-serif" font-size="24">{html.escape(title)}</text>',
        f'<rect x="{left:.2f}" y="{bottom - plot_height:.2f}" '
        f'width="{plot_width:.2f}" height="{plot_height:.2f}" '
        'fill="none" stroke="#888"/>',
    ]
    for net in nets:
        net = [name for name in net if name in points]
        for index, name in enumerate(net):
            for other in net[index + 1:]:
                x1, y1, _ = points[name]
                x2, y2, _ = points[other]
                px1, py1 = position(x1, y1)
                px2, py2 = position(x2, y2)
                lines.append(
                    f'<line x1="{px1:.2f}" y1="{py1:.2f}" '
                    f'x2="{px2:.2f}" y2="{py2:.2f}" '
                    'stroke="#93c5fd" stroke-width="1"/>')
    for name, (x, y, kind) in points.items():
        px, py = position(x, y)
        if kind == "cell":
            lines.append(
                f'<circle cx="{px:.2f}" cy="{py:.2f}" r="5" '
                'fill="#2878b5" fill-opacity="0.8"/>')
        else:
            lines.append(
                f'<rect x="{px - 5:.2f}" y="{py - 5:.2f}" '
                'width="10" height="10" fill="#d62728"/>')
        lines.append(
            f'<text x="{px + 7:.2f}" y="{py - 7:.2f}" '
            f'font-family="sans-serif" font-size="10">'
            f'{html.escape(name)}</text>')
    lines.append("</svg>")
    filename.write_text("\n".join(lines), encoding="utf-8")


def draw_png(filename, pre, post, nets, wirelengths, basename):
    canvas = Canvas(PNG_WIDTH, PNG_HEIGHT)

    def panel(points, title, left, top, width=750, height=560):
        xs = [point[0] for point in points.values()]
        ys = [point[1] for point in points.values()]
        min_x, max_x = min(xs), max(xs)
        min_y, max_y = min(ys), max(ys)
        span_x = max(max_x - min_x, 1.0)
        span_y = max(max_y - min_y, 1.0)
        scale = min((width - 100) / span_x, (height - 100) / span_y)
        plot_width = span_x * scale
        plot_height = span_y * scale
        plot_left = left + (width - plot_width) / 2
        plot_bottom = top + (height + plot_height) / 2

        def position(x, y):
            return (round(plot_left + (x - min_x) * scale),
                    round(plot_bottom - (y - min_y) * scale))

        canvas.text(left + 20, top + 10, title)
        canvas.line(round(plot_left), round(plot_bottom - plot_height),
                    round(plot_left + plot_width), round(plot_bottom - plot_height),
                    (80, 80, 80))
        canvas.line(round(plot_left), round(plot_bottom - plot_height),
                    round(plot_left), round(plot_bottom),
                    (80, 80, 80))
        for net in nets:
            net = [name for name in net if name in points]
            for index, name in enumerate(net):
                for other in net[index + 1:]:
                    x1, y1, _ = points[name]
                    x2, y2, _ = points[other]
                    canvas.line(*position(x1, y1), *position(x2, y2),
                                (180, 205, 230))
        for name, (x, y, kind) in points.items():
            px, py = position(x, y)
            canvas.circle(px, py, 4 if kind == "cell" else 5,
                          (40, 120, 181) if kind == "cell" else (214, 39, 40))

    canvas.text(20, 20, f"{basename} PHASE 2")
    panel(pre, "BEFORE SPREADING", 20, 60)
    panel(post, "AFTER SPREADING", 830, 60)

    chart_left, chart_top = 50, 780
    chart_width, chart_height = 1500, 100
    canvas.line(chart_left, chart_top, chart_left + chart_width, chart_top,
                (80, 80, 80))
    canvas.line(chart_left, chart_top, chart_left,
                chart_top - chart_height, (80, 80, 80))
    values = [value for _, value in wirelengths]
    minimum = min(values)
    maximum = max(values)
    span = max(maximum - minimum, 1e-9)
    coordinates = []
    for index, (_, value) in enumerate(wirelengths):
        x = chart_left + index * chart_width / max(len(wirelengths) - 1, 1)
        y = chart_top - (value - minimum) / span * (chart_height - 10)
        coordinates.append((round(x), round(y)))
    for start, end in zip(coordinates, coordinates[1:]):
        canvas.line(*start, *end, (40, 120, 181))
    for point in coordinates:
        canvas.circle(*point, 4, (40, 120, 181))
    canvas.text(50, 730, "WIRELENGTH")
    canvas.save(filename)


def main():
    if len(sys.argv) > 2:
        print(
            f"Usage: {Path(sys.argv[0]).name} [benchmark-basename]",
            file=sys.stderr,
        )
        return 2

    if len(sys.argv) == 2:
        basename = sys.argv[1].removesuffix(".net")
        png_name = f"{basename}_visualizer_plot.png"
        pre_svg_name = f"{basename}_pre_spreading.svg"
        post_svg_name = f"{basename}_post_spreading.svg"
    else:
        matches = sorted(Path(".").glob("*_pre_spreading.txt"))
        if len(matches) != 1:
            print(
                "Visualizer: specify a benchmark basename or leave exactly "
                "one *_pre_spreading.txt file",
                file=sys.stderr,
            )
            return 2
        basename = matches[0].name.removesuffix("_pre_spreading.txt")
        png_name = "visualizer_plot.png"
        pre_svg_name = "pre_spreading.svg"
        post_svg_name = "post_spreading.svg"
    try:
        pre = read_placement(Path(f"{basename}_pre_spreading.txt"))
        post = read_placement(Path(f"{basename}_post_spreading.txt"))
        wirelengths = read_wirelengths(Path(f"{basename}_wire_length.txt"))
        nets = read_nets(Path(f"{basename}.net"))
        svg_points(
            Path(pre_svg_name),
            pre, nets, f"{basename} Phase 2: before spreading")
        svg_points(
            Path(post_svg_name),
            post, nets, f"{basename} Phase 2: after spreading")
        draw_png(
            png_name,
            pre, post, nets, wirelengths, basename)
    except (OSError, KeyError, ValueError) as error:
        print(f"Visualizer: {error}", file=sys.stderr)
        return 1

    print(
        f"Wrote {png_name}, {pre_svg_name}, and {post_svg_name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
