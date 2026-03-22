import socket
import tkinter as tk

PORT = 4211
MAX_POINTS = 120
GRAPH_W = 380
GRAPH_H = 120
GRAPH_PAD = 10

root = tk.Tk()
root.title("Robot Telemetry")
root.geometry("460x420")

left_rpm_var = tk.StringVar(value="0.00")
right_rpm_var = tk.StringVar(value="0.00")
left_count_var = tk.StringVar(value="0")
right_count_var = tk.StringVar(value="0")
mode_var = tk.StringVar(value="0")
status_var = tk.StringVar(value="Waiting for telemetry...")

left_history = []
right_history = []


def make_row(label_text, variable, row):
    tk.Label(root, text=label_text, font=("Arial", 12, "bold")).grid(
        row=row, column=0, sticky="w", padx=12, pady=6
    )
    tk.Label(root, textvariable=variable, font=("Arial", 12)).grid(
        row=row, column=1, sticky="w", padx=12, pady=6
    )


make_row("Left RPM", left_rpm_var, 0)
make_row("Right RPM", right_rpm_var, 1)
make_row("Left Count", left_count_var, 2)
make_row("Right Count", right_count_var, 3)
make_row("Mode", mode_var, 4)

tk.Label(root, text="RPM graph", font=("Arial", 12, "bold")).grid(
    row=5, column=0, sticky="w", padx=12, pady=(12, 4)
)

graph = tk.Canvas(root, width=GRAPH_W, height=GRAPH_H, bg="white", highlightthickness=1)
graph.grid(row=6, column=0, columnspan=2, padx=12, pady=6)

legend = tk.Label(
    root,
    text="Blue = left RPM    Red = right RPM",
    font=("Arial", 10)
)
legend.grid(row=7, column=0, columnspan=2, sticky="w", padx=12, pady=(0, 8))

tk.Label(root, textvariable=status_var, font=("Arial", 10)).grid(
    row=8, column=0, columnspan=2, sticky="w", padx=12, pady=8
)

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("0.0.0.0", PORT))
sock.setblocking(False)

print(f"Telemetry listening on UDP {PORT}...")


def append_history_point(history, value):
    history.append(value)
    if len(history) > MAX_POINTS:
        history.pop(0)


def draw_graph():
    graph.delete("all")

    width = GRAPH_W
    height = GRAPH_H
    pad = GRAPH_PAD

    graph.create_rectangle(pad, pad, width - pad, height - pad)

    mid_y = height / 2
    graph.create_line(pad, mid_y, width - pad, mid_y, dash=(3, 3))

    if not left_history and not right_history:
        graph.create_text(width / 2, height / 2, text="No telemetry yet")
        return

    all_values = left_history + right_history
    max_rpm = max(10.0, max(all_values))

    graph.create_text(
        pad + 4,
        pad + 4,
        anchor="nw",
        text=f"0 to {max_rpm:.1f} RPM",
        font=("Arial", 8)
    )

    def plot_line(history, color):
        if len(history) < 2:
            return

        x0 = pad
        x1 = width - pad
        y0 = height - pad
        y1 = pad

        points = []
        count = len(history)

        for index, value in enumerate(history):
            if count == 1:
                x = x0
            else:
                x = x0 + (index / (count - 1)) * (x1 - x0)

            fraction = 0.0 if max_rpm <= 0 else (value / max_rpm)
            fraction = max(0.0, min(1.0, fraction))
            y = y0 - fraction * (y0 - y1)

            points.extend([x, y])

        graph.create_line(*points, fill=color, width=2)

    plot_line(left_history, "blue")
    plot_line(right_history, "red")


def poll_telemetry():
    try:
        while True:
            data, addr = sock.recvfrom(1024)
            message = data.decode(errors="ignore").strip()
            print("RX:", addr, message)

            parts = message.split(",")
            if len(parts) == 6 and parts[0] == "TEL":
                left_rpm = float(parts[1])
                right_rpm = float(parts[2])

                left_rpm_var.set(parts[1])
                right_rpm_var.set(parts[2])
                left_count_var.set(parts[3])
                right_count_var.set(parts[4])
                mode_var.set(parts[5])
                status_var.set(f"Receiving from {addr[0]}:{addr[1]}")

                append_history_point(left_history, left_rpm)
                append_history_point(right_history, right_rpm)
                draw_graph()

    except BlockingIOError:
        pass

    root.after(50, poll_telemetry)


draw_graph()
poll_telemetry()
root.mainloop()