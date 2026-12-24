import math
import struct
import sys

WIDTH, HEIGHT = 512, 256


def soft(value, edge, width):
    return 1 / (1 + math.exp(max(-40, min(40, (value - edge) / width))))


def panel(azimuth, height, centre, rise, wide, tall):
    turn = abs((azimuth - centre + math.pi) % math.tau - math.pi)
    return soft(turn, wide, 0.035) * soft(abs(height - rise), tall, 0.03)


def light(azimuth, height):
    sky = 0.95 + 0.45 * max(0, height)
    floor = 0.92 * soft(-height, -0.02, 0.08) if height < 0 else 0
    base = max(sky if height >= 0 else 0.72, floor)
    colour = [base * 0.98, base, base * 1.04]
    for centre, rise, wide, tall, power, tint in (
        (-0.75, 0.62, 0.42, 0.3, 6.5, (1, 0.985, 0.96)),
        (1.15, 0.36, 0.16, 0.42, 4.2, (0.95, 0.98, 1)),
        (2.95, 0.55, 0.6, 0.14, 4.6, (1, 1, 1)),
        (-2.35, 0.25, 0.12, 0.35, 2.6, (0.96, 0.98, 1)),
    ):
        glow = power * panel(azimuth, height, centre, rise, wide, tall)
        colour = [c + glow * t for c, t in zip(colour, tint)]
    return colour


def encode(colour):
    peak = max(colour)
    mantissa, exponent = math.frexp(peak)
    scale = mantissa * 256 / peak
    return struct.pack("4B", *(min(255, int(c * scale)) for c in colour), exponent + 128)


with open(sys.argv[1], "wb") as file:
    file.write(b"#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y %d +X %d\n" % (HEIGHT, WIDTH))
    for row in range(HEIGHT):
        height = math.sin((0.5 - (row + 0.5) / HEIGHT) * math.pi)
        for column in range(WIDTH):
            file.write(encode(light(((column + 0.5) / WIDTH - 0.5) * math.tau, height)))
