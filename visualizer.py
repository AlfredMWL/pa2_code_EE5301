#!/usr/bin/env python3
"""Visualize FastPlace Phase 2 text outputs."""

import sys
from pathlib import Path

from png_renderer import Canvas


PNG_WIDTH = 1600
PNG_HEIGHT = 900


# Reads cell and pad coordinates from a placement text file.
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


# Reads the initial and per-iteration wirelength series.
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


# Extracts each hyperedge's node names from a benchmark netlist.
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


# Draws before/after placements and wirelength history into one PNG.
def draw_png(filename, pre, post, nets, wirelengths, basename):
    canvas = Canvas(PNG_WIDTH, PNG_HEIGHT)

    # Draws a placement panel with its nets, cells, and fixed pads.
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

        # Maps placement coordinates to pixel coordinates in this panel.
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


# Finds output folders in the current folder or its immediate children.
def output_directories():
    current = Path.cwd()
    required = ("pre_spreading.txt", "post_spreading.txt", "wire_length.txt")
    if all((current / filename).is_file() for filename in required):
        return [current]
    return sorted(
        directory for directory in current.iterdir()
        if directory.is_dir() and
        all((directory / filename).is_file() for filename in required)
    )


# Loads one benchmark's outputs and writes its visualization PNG.
def visualize(output_dir):
    pre_file = output_dir / "pre_spreading.txt"
    first_line = pre_file.read_text(encoding="utf-8").splitlines()[0]
    prefix = "# benchmark="
    if not first_line.startswith(prefix):
        raise ValueError(f"{pre_file} is missing benchmark metadata")
    basename = first_line[len(prefix):].strip()
    if not basename:
        raise ValueError(f"{pre_file} has an empty benchmark name")

    net_file = output_dir.parent / f"{basename}.net"
    if not net_file.is_file():
        net_file = output_dir / f"{basename}.net"

    pre = read_placement(pre_file)
    post = read_placement(output_dir / "post_spreading.txt")
    wirelengths = read_wirelengths(output_dir / "wire_length.txt")
    nets = read_nets(net_file)
    output_file = output_dir / "visualizer_plot.png"
    draw_png(output_file, pre, post, nets, wirelengths, basename)
    print(f"Wrote {output_file}")


# Selects benchmark folders from arguments and reports visualization errors.
def main():
    if len(sys.argv) > 2:
        print(
            f"Usage: {Path(sys.argv[0]).name} [benchmark-folder]",
            file=sys.stderr,
        )
        return 2

    if len(sys.argv) == 2:
        output_dir = Path(sys.argv[1])
        if not output_dir.is_dir():
            print(f"Visualizer: benchmark folder not found: {output_dir}",
                  file=sys.stderr)
            return 1
        directories = [output_dir]
    else:
        directories = output_directories()
        if not directories:
            print(
                "Visualizer: no benchmark output folders found; run "
                "suraj_parser <benchmark> first",
                file=sys.stderr,
            )
            return 1

    try:
        for output_dir in directories:
            visualize(output_dir)
    except (OSError, IndexError, KeyError, ValueError) as error:
        print(f"Visualizer: {error}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
