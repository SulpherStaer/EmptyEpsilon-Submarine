#!/usr/bin/env python3
"""Draws the steel look of the stations: the hull behind them, the ring around a scope, and the buttons and readouts.

Usage: python3 submarine/tools/make_hull_images.py    (needs numpy and Pillow)
Writes into resources/gui/. All pictures are grey, because the game tints them with the colour of the station's theme.
Each one is a height map in pixels, lit from the top left.
"""
import os
import numpy as np
from PIL import Image

GUI = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "resources", "gui")
RANDOM = np.random.default_rng(7)


def noise(size, scale):
    """Smooth noise that tiles, about -1 to 1. Scale is the size of its blobs in pixels."""
    spectrum = np.fft.fft2(RANDOM.standard_normal((size, size)))
    frequency = np.hypot(np.fft.fftfreq(size)[:, None], np.fft.fftfreq(size)[None, :])
    field = np.real(np.fft.ifft2(spectrum * np.exp(-(frequency * scale * 2.5) ** 2)))
    return field / (field.std() * 2.5)


def smooth(low, high, value):
    step = np.clip((value - low) / (high - low), 0.0, 1.0)
    return step * step * (3.0 - 2.0 * step)


def light(height, strength=1.0, shine=0.35):
    """Brightness around 1.0 for a height map, which wraps around its edges."""
    slope_x = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * 0.5 * strength
    slope_y = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * 0.5 * strength
    length = np.sqrt(slope_x ** 2 + slope_y ** 2 + 1.0)
    facing = (slope_x * 0.45 + slope_y * 0.65 + 0.62) / length
    return facing / 0.62 + shine * np.clip((facing - 0.8) / 0.2, 0.0, 1.0) ** 3


def save(name, grey, alpha=None):
    grey = np.clip(grey, 0.0, 1.0)
    alpha = np.ones_like(grey) if alpha is None else np.clip(alpha, 0.0, 1.0)
    pixels = np.dstack([grey, grey, grey, alpha]) * 255.0 + 0.5
    Image.fromarray(pixels.astype(np.uint8), "RGBA").save(os.path.join(GUI, name), optimize=True)


def bolt(distance_x, distance_y, radius, turn):
    """Height and shadow of a hexagon bolt head on a washer."""
    distance = np.hypot(distance_x, distance_y)
    angle = np.arctan2(distance_y, distance_x) + turn
    hexagon = distance * np.cos((angle % (np.pi / 3.0)) - np.pi / 6.0)
    washer = 1.0 - smooth(radius * 1.25, radius * 1.4, distance)
    head = 1.0 - smooth(radius * 0.78, radius * 0.92, hexagon)
    return washer * radius * 0.12 + head * radius * 0.4, 1.0 - smooth(radius * 1.2, radius * 2.1, distance)


def hull():
    size = 2048                     # spans hull_tile in src/screenComponents/hullBackground.cpp
    unit = size / 900.0
    y, x = np.mgrid[0:size, 0:size] / unit
    height = noise(size, 220) * 6.0 + noise(size, 1.2) * 0.16
    paint = 1.0 + noise(size, 200) * 0.10 + noise(size, 12) * 0.018 + RANDOM.standard_normal((size, size)) * 0.018
    shadow = np.zeros((size, size))

    # The frame: a raised band over the left and right edge of the tile, with bolts on it.
    from_edge = np.minimum(x, 900.0 - x)
    band = 1.0 - smooth(19.0, 21.5, from_edge)
    height += band * 9.0
    shadow = np.maximum(shadow, (1.0 - smooth(20.0, 34.0, from_edge)) * (1.0 - band) * 0.55)

    # Welds between the plates: a low bead of overlapping ripples.
    for weld, start, end in ((225.0, 0.0, 900.0), (675.0, 0.0, 900.0)):
        ripple = 0.93 + 0.07 * np.cos((x + ((y - weld) / 2.2) ** 2) * 2.0 * np.pi / 3.0)
        bead = np.clip(1.0 - ((y - weld) / 3.4) ** 2, 0.0, 1.0) * ripple * (1.0 - band)
        height += bead * 4.0
        shadow = np.maximum(shadow, np.exp(-((y - weld) / 11.0) ** 2) * 0.28 * (1.0 - band))

    for index in range(12):
        centre_y = 37.5 + index * 75.0
        for centre_x in (0.0, 900.0):
            head, dark = bolt((x - centre_x) * unit, (y - centre_y) * unit, 7.2 * unit, index * 1.7)
            height += head
            shadow = np.maximum(shadow, dark * 0.45)
        # Water has run down from some of the bolts.
        if index % 3 == 1:
            run = np.exp(-((from_edge - 1.0) / 5.0) ** 2) * smooth(centre_y, centre_y + 12.0, y) * (1.0 - smooth(centre_y + 20.0, centre_y + 68.0, y))
            paint -= run * 0.16

    # Scratches, worn down to the metal.
    for _ in range(26):
        x0, y0 = RANDOM.uniform(40.0, 860.0), RANDOM.uniform(0.0, 900.0)
        angle, length = RANDOM.uniform(-0.5, 0.5), RANDOM.uniform(12.0, 60.0)
        along = (x - x0) * np.cos(angle) + (y - y0) * np.sin(angle)
        across = (y - y0) * np.cos(angle) - (x - x0) * np.sin(angle)
        paint += np.exp(-(across / 0.45) ** 2) * smooth(0.0, 6.0, along) * (1.0 - smooth(length - 6.0, length, along)) * RANDOM.uniform(0.08, 0.28)

    save("background/hull.png", 0.235 * paint * light(height, 0.55) * (1.0 - shadow))


def bezel():
    size = 2048                     # the picture spans bezel_reach times the scope's radius (hullBackground.cpp)
    reach, outer = 1.16, 1.10
    unit = size / 2.0 / reach
    y, x = (np.mgrid[0:size, 0:size] + 0.5 - size / 2.0) / unit
    radius = np.hypot(x, y)
    angle = np.arctan2(y, x)
    ring = smooth(0.9965, 1.0, radius) * (1.0 - smooth(outer - 0.002, outer, radius))
    height = smooth(0.998, 1.014, radius) * 16.0 - smooth(outer - 0.016, outer, radius) * 18.0
    height -= np.exp(-((radius - 1.086) / 0.0018) ** 2) * 4.0
    # Turned on a lathe: fine grooves around, brighter where they face the light.
    grooves = np.interp(radius, np.linspace(0.98, 1.12, 420), RANDOM.standard_normal(420))
    sheen = np.cos(2.0 * (angle + 0.95)) * 0.13 + np.cos(6.0 * angle + 0.6) * 0.025
    paint = 1.0 + grooves * 0.035 + sheen + noise(size, 60) * 0.05 + RANDOM.standard_normal((size, size)) * 0.012
    shadow = np.zeros((size, size))
    for index in range(12):
        turn = (index * 30.0 + 15.0) * np.pi / 180.0    # between the numbers, which are at every 30 degrees
        head, dark = bolt((x - 1.05 * np.cos(turn)) * unit, (y - 1.05 * np.sin(turn)) * unit, 0.0165 * unit, index * 1.1)
        height += head
        shadow = np.maximum(shadow, dark * 0.45)
    grey = 0.30 * paint * light(height, 0.6, 0.6) * (1.0 - shadow)
    # It casts a shadow on the hull around it and on the glass inside it.
    below = np.hypot(x - 0.008, y - 0.014)
    cast = (1.0 - smooth(outer - 0.01, reach - 0.015, below)) * 0.75 * (radius > outer - 0.002)
    glass = smooth(0.955, 1.0, np.hypot(x + 0.006, y + 0.010)) * 0.75 * (radius < 1.0)
    save("bezel.png", grey * ring, np.maximum(ring, np.maximum(cast, glass)))

    # The lamp under the inner edge, drawn in the scope's own colour.
    glow = np.exp(-((radius - 1.0035) / 0.0022) ** 2) + np.exp(-np.abs(radius - 1.003) / 0.011) * 0.30
    save("bezelLight.png", np.ones((size, size)), glow)


def rounded(size, corner, inset=0.0):
    """Distance in pixels to the edge of a square with round corners: negative inside."""
    y, x = np.abs(np.mgrid[0:size, 0:size] + 0.5 - size / 2.0)
    half = size / 2.0 - inset - corner
    return np.hypot(np.maximum(x - half, 0.0), np.maximum(y - half, 0.0)) + np.minimum(np.maximum(x, y) - half, 0.0) - corner


def plate(name, face, rim, metal):
    """A button: a flat engraved plate with a screw in each corner. The middle columns get stretched."""
    size = 192
    y, x = np.mgrid[0:size, 0:size] + 0.5
    from_middle = np.abs(np.stack([x, y]) - size / 2.0)
    half = size / 2.0 - 5.0
    edge = np.maximum(from_middle.max(0) - half, (from_middle.sum(0) - 2.0 * half + 8.0) * 0.7071)   # the corners are cut off
    line = smooth(-7.0, -5.5, edge)
    grey = face * (1.0 - line) + rim * line
    for centre_x in (26.0, size - 26.0):
        for centre_y in (26.0, size - 26.0):
            distance = np.hypot(x - centre_x, y - centre_y)
            turn = 0.6 + centre_x * 0.02 + centre_y * 0.013
            from_slot = np.abs((x - centre_x) * np.sin(turn) - (y - centre_y) * np.cos(turn))
            head = 1.0 - smooth(10.5, 12.0, distance)
            screw = metal * (1.1 - 0.025 * (y - centre_y)) * (0.25 + 0.75 * smooth(1.5, 2.8, from_slot))
            grey = grey * (1.0 - 0.7 * (1.0 - smooth(12.0, 15.0, distance)))
            grey = grey * (1.0 - head) + screw * head
    save("widget/" + name, grey, np.maximum(1.0 - smooth(-1.0, 1.0, edge), (1.0 - smooth(-2.0, 5.0, edge)) * 0.6))


def window(name, face, rim, corner=12.0, alpha=0.94):
    """A readout sunk into the panel: dark, with a shadow under its top edge and light on its bottom one."""
    size = 192
    y, x = np.mgrid[0:size, 0:size] / size
    edge = rounded(size, corner, 5.0)
    body = 1.0 - smooth(-1.0, 1.0, edge)
    grey = face * (0.55 + 0.6 * smooth(0.0, 0.5, y))
    line = np.exp(-((edge + 2.0) / 2.2) ** 2)
    grey = grey * (1.0 - line) + rim * (0.35 + 1.0 * y) * line
    save("widget/" + name, grey, body * alpha)


def panel():
    size = 256                      # the corners are drawn at the theme's panel size, so a bolt fits in each
    edge = rounded(size, 30.0, 5.0)
    y, x = np.mgrid[0:size, 0:size] + 0.5
    height = -smooth(-10.0, 0.0, edge) * 10.0 + noise(size, 3) * 0.25
    shadow = np.zeros((size, size))
    for centre_x in (46.0, size - 46.0):
        for centre_y in (46.0, size - 46.0):
            head, dark = bolt(x - centre_x, y - centre_y, 17.0, centre_x + centre_y)
            height += head
            shadow = np.maximum(shadow, dark * 0.45)
    save("widget/PanelBackground.png", 0.20 * light(height, 0.55) * (1.0 - shadow), 1.0 - smooth(-1.0, 1.0, edge))


def knob(name):
    size = 192
    y, x = (np.mgrid[0:size, 0:size] + 0.5 - size / 2.0) / (size / 2.0)
    radius = np.hypot(x, y)
    height = (1.0 - smooth(0.55, 0.78, radius)) * 16.0 - np.exp(-((radius - 0.42) / 0.05) ** 2) * 4.0
    grey = 0.62 * light(height, 0.5, 0.4) * (1.0 + 0.10 * np.cos(2.0 * (np.arctan2(y, x) + 0.9)))
    save("widget/" + name, grey, np.maximum(1.0 - smooth(0.76, 0.79, radius), (1.0 - smooth(0.74, 0.95, radius)) * 0.6))


def dial():
    """The aiming dial. It covers the ring around a scope, so that shows as its track: only a dark groove and a slider."""
    size = 2048                     # the outer edge is the edge of the picture; a click counts from 0.875 (gui2_rotationdial.cpp)
    y, x = (np.mgrid[0:size, 0:size] + 0.5 - size / 2.0) / (size / 2.0)
    radius = np.hypot(x, y)
    groove = smooth(0.925, 0.930, radius) * (1.0 - smooth(0.980, 0.985, radius))
    save("widget/dial_background.png", np.zeros((size, size)), groove * 0.55)

    # The slider, at the top of the picture: a steel block with a lit line where it aims.
    along = x * size / 2.0
    across = (radius - 0.955) * size / 2.0
    edge = np.maximum(np.abs(along) - 62.0, np.abs(across) - 40.0)
    block = (1.0 - smooth(-1.0, 1.0, edge)) * (y < 0.0)
    height = -smooth(-9.0, 0.0, edge) * 9.0 + np.where(np.abs(along) > 22.0, np.cos(along * 2.0 * np.pi / 13.0) * 2.0, 0.0)
    line = np.exp(-(along / 4.5) ** 2) * (np.abs(across) < 30.0)
    cast = (1.0 - smooth(0.0, 12.0, edge)) * 0.6 * (y < 0.0)
    save("widget/dial_button.png", 0.46 * light(height, 0.55, 0.4) * (1.0 - line) * block + line, np.maximum(block, cast))


def gauge():
    """A round window in a steel ring, clamped on the ring around a scope. The game writes a distance in it."""
    size = 192
    y, x = (np.mgrid[0:size, 0:size] + 0.5 - size / 2.0) / (size / 2.0)
    radius = np.hypot(x, y)
    rim = smooth(0.74, 0.77, radius)
    height = smooth(0.74, 0.80, radius) * 7.0 - smooth(0.84, 0.90, radius) * 9.0
    glass = 0.035 + 0.05 * smooth(0.0, 0.75, y)
    grey = 0.50 * light(height, 0.55, 0.6) * rim + glass * (1.0 - rim)
    save("widget/rimGauge.png", grey, np.maximum(1.0 - smooth(0.88, 0.90, radius), (1.0 - smooth(0.82, 1.0, radius)) * 0.7))


def pointer():
    """The needle of a gauge. It points right, from the middle of the picture to its edge; the gauge covers its start."""
    size = 192
    y, x = (np.mgrid[0:size, 0:size] + 0.5 - size / 2.0) / (size / 2.0)
    edge = np.abs(y) - (0.94 - x) * 0.34        # below zero is inside
    ahead = smooth(0.0, 0.02, x)
    blade = 1.0 - smooth(-0.015, 0.015, edge)
    grey = np.where(y < 0.0, 1.0, 0.72) * blade     # two faces, with a ridge between them
    save("widget/rimPointer.png", grey, (1.0 - smooth(0.03, 0.08, edge)) * ahead * 0.95)


def lamp():
    """A small lit lens, drawn in the colour it stands for."""
    size = 64
    y, x = (np.mgrid[0:size, 0:size] + 0.5 - size / 2.0) / (size / 2.0)
    radius = np.hypot(x, y)
    grey = 1.0 - 0.35 * smooth(0.45, 0.95, radius)
    save("widget/lamp.png", grey, 1.0 - smooth(0.90, 0.96, radius))


def shade():
    """The corners of the room, where the lamps don't reach: black, drawn over the hull and stretched to the screen."""
    size = 256
    y, x = (np.mgrid[0:size, 0:size] + 0.5 - size / 2.0) / (size / 2.0)
    dark = smooth(0.55, 1.45, np.hypot(x, y * 0.9 + 0.12)) * 0.72
    save("background/hullShade.png", np.zeros((size, size)), dark + RANDOM.uniform(-0.002, 0.002, (size, size)))


hull()
shade()
bezel()
dial()
panel()
plate("ButtonBackground.png", 0.07, 0.40, 0.5)
plate("ButtonBackground.hover.png", 0.13, 0.75, 0.6)
plate("ButtonBackground.disabled.png", 0.09, 0.17, 0.22)
plate("ButtonBackground.active.png", 0.80, 1.0, 0.5)
plate("SelectorBackground.png", 0.07, 0.28, 0.4)
gauge()
pointer()
lamp()
window("KeyValueBackground.png", 0.06, 0.34)
window("LabelBackground.png", 0.06, 0.34)
window("ProgressbarBackground.png", 0.05, 0.34)
window("TextEntryBackground.png", 0.05, 0.40)
window("TextEntryBackground.focused.png", 0.07, 1.0)
window("SliderBackground.png", 0.05, 0.36, corner=60.0)
window("ScrollbarBackground.png", 0.05, 0.30, corner=40.0)
knob("SliderKnob.png")
knob("ScrollbarSelection.png")
