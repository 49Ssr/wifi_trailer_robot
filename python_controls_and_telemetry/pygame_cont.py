import socket
import sys
import time

import pygame

PORT = 4210
SEND_HZ = 50
DEADZONE = 0.05

TRIGGER_L_AXIS = 4
TRIGGER_R_AXIS = 5


def discover_robot_ip():
    """Broadcast a simple discovery request until the robot responds."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    sock.settimeout(0.5)
    sock.bind(("0.0.0.0", 0))

    discovery_targets = [
        ("255.255.255.255", PORT),
        ("192.168.137.255", PORT),
    ]

    print("Searching for UNO (WHO)...")

    while True:
        for target in discovery_targets:
            try:
                sock.sendto(b"WHO", target)
            except OSError:
                pass

        try:
            data, addr = sock.recvfrom(256)
        except socket.timeout:
            continue

        text = data.decode(errors="ignore").strip()
        print("RX:", addr, text)

        if text.startswith("UNO_R4"):
            parts = text.split()
            if len(parts) >= 3:
                ip = parts[1]
                print("Found UNO at", ip)
                return ip


def apply_deadzone(value: float) -> float:
    if abs(value) < DEADZONE:
        return 0.0
    return value


def read_axis_safe(joystick, axis_index: int) -> float:
    if 0 <= axis_index < joystick.get_numaxes():
        return joystick.get_axis(axis_index)
    return 0.0


def normalize_trigger_axis(raw_value: float) -> float:
    value = (raw_value + 1.0) * 0.5

    if value < 0.0:
        value = 0.0
    if value > 1.0:
        value = 1.0

    return value


def read_inputs(joystick):
    lx = apply_deadzone(read_axis_safe(joystick, 0))
    ly = apply_deadzone(read_axis_safe(joystick, 1))
    rx = apply_deadzone(read_axis_safe(joystick, 2))
    ry = apply_deadzone(read_axis_safe(joystick, 3))

    raw_l2 = read_axis_safe(joystick, TRIGGER_L_AXIS)
    raw_r2 = read_axis_safe(joystick, TRIGGER_R_AXIS)

    l2 = normalize_trigger_axis(raw_l2)
    r2 = normalize_trigger_axis(raw_r2)

    mask = 0
    for button_index in range(min(joystick.get_numbuttons(), 32)):
        if joystick.get_button(button_index):
            mask |= (1 << button_index)

    return lx, ly, rx, ry, l2, r2, mask


def format_axis_dump(joystick) -> str:
    values = []
    for axis_index in range(joystick.get_numaxes()):
        values.append(f"a{axis_index}={joystick.get_axis(axis_index):.3f}")
    return " ".join(values)


def main():
    pygame.init()
    pygame.joystick.init()

    if pygame.joystick.get_count() == 0:
        print("No controller detected.")
        return

    joystick = pygame.joystick.Joystick(0)
    joystick.init()

    print("Controller:", joystick.get_name())
    print("Axes:", joystick.get_numaxes(), "Buttons:", joystick.get_numbuttons())
    print("Using trigger axes:", TRIGGER_L_AXIS, TRIGGER_R_AXIS)

    robot_ip = discover_robot_ip()
    target = (robot_ip, PORT)
    print("Sending UDP to", target)

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    send_interval = 1.0 / SEND_HZ
    last_send = time.perf_counter()
    last_print = 0.0

    while True:
        pygame.event.pump()

        now = time.perf_counter()
        if (now - last_send) < send_interval:
            time.sleep(0.001)
            continue

        last_send = now

        lx, ly, rx, ry, l2, r2, mask = read_inputs(joystick)
        message = f"{lx:.3f},{ly:.3f},{rx:.3f},{ry:.3f},{l2:.3f},{r2:.3f},{mask}"

        try:
            sock.sendto(message.encode("ascii"), target)
        except OSError as exc:
            print("Send error:", exc)

        if (now - last_print) > 0.5:
            last_print = now
            print("TX:", message)
            print(format_axis_dump(joystick))


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(0)