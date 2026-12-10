#!/usr/bin/env python3
"""Draws every figure in docs/img/. Run from anywhere: python3 docs/make_figures.py

Plain SVG, no dependencies. Edit a figure here and rerun, rather than editing the
SVG files by hand, so the drawings stay consistent.
"""
import math
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'img')

FONT = 'Helvetica, Arial, sans-serif'
INK, MUTED = '#222', '#666'
BB_BODY, BB_EDGE, BB_CHANNEL, HOLE = '#f3efe6', '#cfc6b3', '#e4ddcc', '#6b6455'
PCB, PCB_EDGE, PIN, PIN_EDGE = '#1f3b2d', '#0f2219', '#d9b24c', '#8a6d1f'
PLASTIC, SOLDER, SOLDER_EDGE, COPPER = '#2b2b2b', '#c3c8cf', '#7d838c', '#c98a3a'
RED, BLUE, GREEN, ORANGE, PURPLE, GREY = '#d62828', '#1d6fd1', '#16a05a', '#e07a00', '#7b4fb8', '#8a8a8a'


def esc(s):
    return s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')


class Svg:
    def __init__(self, w, h, title):
        self.w, self.h = w, h
        self.o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" '
                  f'font-family="{FONT}">', f'<title>{esc(title)}</title>', f'<rect width="{w}" height="{h}" fill="#fff"/>']

    def add(self, s):
        self.o.append(s)

    def text(self, x, y, s, size=13, anchor='start', fill=INK, weight='normal'):
        self.add(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" text-anchor="{anchor}" fill="{fill}" '
                 f'font-weight="{weight}">{esc(s)}</text>')

    def lines(self, x, y, lines, size=13, gap=None, **kw):
        gap = gap or round(size * 1.45)
        for i, line in enumerate(lines):
            self.text(x, y + i * gap, line, size, **kw)
        return y + len(lines) * gap

    def heading(self, s, sub=None):
        self.text(self.w / 2, 34, s, 20, 'middle', weight='bold')
        if sub:
            self.text(self.w / 2, 58, sub, 13, 'middle', fill=MUTED)

    def badge(self, x, y, n, fill=INK):
        self.add(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="11" fill="{fill}" stroke="#fff" stroke-width="1.5"/>')
        self.text(x, y + 4.5, str(n), 12, 'middle', fill='#fff', weight='bold')

    def numbered(self, x, y, n, lines, fill=INK, size=13):
        """A badge with text beside it. Returns the y below the text."""
        self.badge(x, y - 4, n, fill)
        return self.lines(x + 20, y, lines, size)

    def arrow(self, x1, y1, x2, y2, color=INK, width=1.6, head=9, dash=None):
        d = f' stroke-dasharray="{dash}"' if dash else ''
        self.add(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{color}" '
                 f'stroke-width="{width}"{d}/>')
        a = math.atan2(y2 - y1, x2 - x1)
        pts = [(x2, y2), (x2 - head * math.cos(a - 0.4), y2 - head * math.sin(a - 0.4)),
               (x2 - head * math.cos(a + 0.4), y2 - head * math.sin(a + 0.4))]
        self.add('<polygon points="' + ' '.join(f'{px:.1f},{py:.1f}' for px, py in pts) + f'" fill="{color}"/>')

    def save(self, name):
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, name), 'w') as f:
            f.write('\n'.join(self.o + ['</svg>']) + '\n')
        print('wrote', os.path.join('docs', 'img', name))


# ---- A breadboard seen from above -------------------------------------------------

class Breadboard:
    # Column positions in hole pitches. The 0.3 in channel sits between e and f.
    # This board has + left of − on both sides (not mirrored).
    COLS = {'L+': 0, 'L-': 1, 'a': 3, 'b': 4, 'c': 5, 'd': 6, 'e': 7,
            'f': 10, 'g': 11, 'h': 12, 'i': 13, 'j': 14, 'R+': 16, 'R-': 17}

    def __init__(self, ox, oy, pitch=24, rows=12, first=1):
        self.ox, self.oy, self.p, self.rows, self.first = ox, oy, pitch, rows, first

    def x(self, col):
        return self.ox + self.COLS[col] * self.p

    def y(self, row):
        return self.oy + (row - self.first) * self.p

    def last(self):
        return self.first + self.rows - 1

    def left(self):
        return self.x('L+') - 0.8 * self.p

    def right(self):
        return self.x('R-') + 0.8 * self.p

    def top(self):
        return self.y(self.first) - 1.2 * self.p

    def bottom(self):
        return self.y(self.last()) + 1.4 * self.p

    def draw(self, s, numbers='both', letters=True, signs='top', body=True):
        p = self.p
        if body:
            s.add(f'<rect x="{self.left():.1f}" y="{self.top():.1f}" width="{self.right() - self.left():.1f}" '
                  f'height="{self.bottom() - self.top():.1f}" rx="10" fill="{BB_BODY}" stroke="{BB_EDGE}"/>')
            cx = (self.x('e') + self.x('f')) / 2
            s.add(f'<rect x="{cx - 0.9 * p:.1f}" y="{self.top() + 4:.1f}" width="{1.8 * p:.1f}" '
                  f'height="{self.bottom() - self.top() - 8:.1f}" fill="{BB_CHANNEL}"/>')
        hs = max(4, p * 0.24)
        for col in self.COLS:
            if col[0] in 'LR':
                color = RED if col.endswith('+') else BLUE
                if body:
                    s.add(f'<line x1="{self.x(col):.1f}" y1="{self.top() + 8:.1f}" x2="{self.x(col):.1f}" '
                          f'y2="{self.bottom() - 8:.1f}" stroke="{color}" stroke-width="1.5" opacity="0.5"/>')
                sy = self.top() - 7 if signs == 'top' else self.bottom() + 16
                if signs:
                    s.text(self.x(col), sy, '+' if col.endswith('+') else '−', 14, 'middle', color, 'bold')
            for r in range(self.first, self.last() + 1):
                s.add(f'<rect x="{self.x(col) - hs / 2:.1f}" y="{self.y(r) - hs / 2:.1f}" width="{hs:.1f}" '
                      f'height="{hs:.1f}" rx="1" fill="{HOLE}"/>')
        fs = max(9, round(p * 0.42))
        for r in range(self.first, self.last() + 1):
            if numbers in ('both', 'left'):
                s.text(self.x('a') - 0.75 * p, self.y(r) + fs * 0.35, str(r), fs, 'end', '#9a917c')
            if numbers in ('both', 'right'):
                s.text(self.x('j') + 0.75 * p, self.y(r) + fs * 0.35, str(r), fs, 'start', '#9a917c')
        if letters:
            for col in 'abcdefghij':
                s.text(self.x(col), self.bottom() - 0.45 * p, col, fs + 1, 'middle', '#9a917c')

    def highlight(self, s, cols, row1, row2, color, opacity=0.22):
        p = self.p
        x1, x2 = self.x(cols[0]) - 0.42 * p, self.x(cols[-1]) + 0.42 * p
        y1, y2 = self.y(row1) - 0.42 * p, self.y(row2) + 0.42 * p
        s.add(f'<rect x="{x1:.1f}" y="{y1:.1f}" width="{x2 - x1:.1f}" height="{y2 - y1:.1f}" rx="{0.3 * p:.1f}" '
              f'fill="{color}" fill-opacity="{opacity}" stroke="{color}" stroke-width="1.5"/>')

    def strip(self, s, col, row1, row2):
        """A header strip seen from above: black plastic with a pin in every hole."""
        p = self.p
        x = self.x(col)
        s.add(f'<rect x="{x - 0.42 * p:.1f}" y="{self.y(row1) - 0.5 * p:.1f}" width="{0.84 * p:.1f}" '
              f'height="{(row2 - row1 + 1) * p:.1f}" rx="2" fill="{PLASTIC}"/>')
        for r in range(row1, row2 + 1):
            s.add(f'<rect x="{x - 0.13 * p:.1f}" y="{self.y(r) - 0.13 * p:.1f}" width="{0.26 * p:.1f}" '
                  f'height="{0.26 * p:.1f}" fill="{PIN}"/>')

    def s3_zero(self, s, labels=True):
        """The S3-Zero on the breadboard: pins in columns c and g, rows 1-9, USB-C toward row 1."""
        p = self.p
        cx = (self.x('c') + self.x('g')) / 2
        bw, bl = 18 / 2.54 * p, 23.5 / 2.54 * p
        by0 = (self.y(1) + self.y(9)) / 2 - bl / 2
        s.add(f'<rect x="{cx - 1.8 * p:.1f}" y="{by0 - 0.9 * p:.1f}" width="{3.6 * p:.1f}" height="{1.25 * p:.1f}" '
              f'rx="4" fill="#b8bcc2" stroke="#7d828a"/>')
        s.text(cx, by0 - 0.3 * p, 'USB-C', max(9, round(p * 0.45)), 'middle', '#333')
        s.add(f'<rect x="{cx - bw / 2:.1f}" y="{by0:.1f}" width="{bw:.1f}" height="{bl:.1f}" rx="6" '
              f'fill="{PCB}" stroke="{PCB_EDGE}"/>')
        left = ['5V', 'GND', '3V3', '1', '2', '3', '4', '5', '6']
        right = ['TX', 'RX', '13', '12', '11', '10', '9', '8', '7']
        fs = max(8, round(p * 0.45))
        for col, names, anchor, dx in (('c', left, 'start', 0.42), ('g', right, 'end', -0.42)):
            for i, name in enumerate(names):
                x, y = self.x(col), self.y(i + 1)
                s.add(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{0.25 * p:.1f}" fill="{PIN}" stroke="{PIN_EDGE}"/>')
                if labels:
                    s.text(x + dx * p, y + fs * 0.35, name, fs, anchor, '#f2f2f2')

    def wire(self, s, a, b, color=INK, bend=-70):
        (x1, y1), (x2, y2) = a, b
        s.add(f'<path d="M {x1:.1f} {y1:.1f} C {x1 + bend:.1f} {y1 + 10:.1f}, {x2 + bend:.1f} {y2 - 10:.1f}, '
              f'{x2:.1f} {y2:.1f}" fill="none" stroke="{color}" stroke-width="{max(3, self.p * 0.17):.1f}" '
              'stroke-linecap="round"/>')
        r = max(3.5, self.p * 0.2)
        s.add(f'<circle cx="{x1:.1f}" cy="{y1:.1f}" r="{r:.1f}" fill="{color}"/>'
              f'<circle cx="{x2:.1f}" cy="{y2:.1f}" r="{r:.1f}" fill="{color}"/>')

    def hole(self, col, row):
        return self.x(col), self.y(row)


# ---- Figures ----------------------------------------------------------------------

def breadboard_basics():
    s = Svg(960, 610, 'How a breadboard works: which holes are connected')
    s.heading('How a breadboard works', 'Holes are joined underneath in fixed groups. Learn these and every wiring step makes sense.')
    b = Breadboard(70, 140, pitch=26, rows=10)
    b.draw(s, numbers='left', signs='bottom')
    b.highlight(s, 'abcde', 3, 3, GREEN, 0.25)
    b.highlight(s, 'fghij', 3, 3, ORANGE, 0.25)
    for col, color in (('L+', RED), ('L-', BLUE)):
        b.highlight(s, [col], 1, 10, color, 0.16)
    b.highlight(s, 'abcde', 6, 6, PURPLE, 0.2)
    b.highlight(s, 'abcde', 7, 7, '#0e8a8a', 0.2)
    chan = (b.x('e') + b.x('f')) / 2
    s.badge(chan - 0.6 * b.p, b.y(3), 1, GREEN)
    s.badge(chan + 0.6 * b.p, b.y(3), 2, ORANGE)
    s.badge((b.x('L+') + b.x('L-')) / 2, b.top() - 12, 3, RED)
    s.badge(chan - 0.6 * b.p, b.y(6.5), 4, PURPLE)

    x, y = 575, 120
    y = s.numbered(x, y, 1, ['One row, holes a to e: all five are joined.',
                             'Push two wires into the same five holes',
                             'and they are connected.'], GREEN) + 16
    y = s.numbered(x, y, 2, ['Holes f to j in the same row are a separate',
                             'connection. The channel in the middle',
                             'splits every row in two.'], ORANGE) + 16
    y = s.numbered(x, y, 3, ['The rails along the edges run the whole',
                             'length: each column is one connection.',
                             'Use them to share power (+, red line)',
                             'and ground (−, blue line).'], RED) + 16
    y = s.numbered(x, y, 4, ['Neighbouring rows are not connected.',
                             'That keeps each pin of a board separate:',
                             'one pin, one row.'], PURPLE) + 16

    # Inside view: one metal clip under five holes.
    ix, iy = 600, y + 34
    s.text(ix, iy - 28, 'Inside, under every group of five holes:', 13, weight='bold')
    s.add(f'<rect x="{ix}" y="{iy - 16}" width="200" height="18" rx="3" fill="{BB_BODY}" stroke="{BB_EDGE}"/>')
    for k in range(5):
        hx = ix + 20 + k * 40
        s.add(f'<rect x="{hx - 4}" y="{iy - 11}" width="8" height="8" fill="{HOLE}"/>')
        s.add(f'<path d="M {hx - 9} {iy + 4} L {hx - 3} {iy + 22} L {hx + 3} {iy + 22} L {hx + 9} {iy + 4}" '
              f'fill="none" stroke="{GREY}" stroke-width="3"/>')
    s.add(f'<line x1="{ix + 8}" y1="{iy + 23}" x2="{ix + 192}" y2="{iy + 23}" stroke="{GREY}" stroke-width="4"/>')
    s.text(ix + 215, iy + 12, 'one metal clip', 13, fill=MUTED)

    y0 = iy + 72
    s.lines(70, y0, ['Your breadboard has row numbers and column letters printed on it. Turn it so row 1 is at the top '
                     'and column a is on the left,',
                     'as in all these drawings. Long breadboards sometimes split the rails halfway: if the red or blue '
                     'line has a gap, the two',
                     'halves are not connected.'],
            13, fill=MUTED)
    s.save('breadboard-basics.svg')


def header_pins():
    s = Svg(960, 470, 'Header pins: the long end goes into the breadboard, the short end through the board')
    s.heading('Header pins', 'A strip of metal pins held by black plastic. The two ends are different lengths.')
    pitch, x0, top = 36, 90, 135
    for k in range(9):
        px = x0 + k * pitch + pitch / 2
        s.add(f'<rect x="{px - 3.5}" y="{top - 34}" width="7" height="34" fill="{PIN}" stroke="{PIN_EDGE}"/>')
        s.add(f'<rect x="{px - 3.5}" y="{top + 24}" width="7" height="78" fill="{PIN}" stroke="{PIN_EDGE}"/>')
    s.add(f'<rect x="{x0}" y="{top}" width="{9 * pitch}" height="24" rx="3" fill="{PLASTIC}"/>')
    for k in range(1, 9):
        gx = x0 + k * pitch
        s.add(f'<line x1="{gx}" y1="{top + 3}" x2="{gx}" y2="{top + 21}" stroke="#555" stroke-width="1"/>')
    rx = x0 + 9 * pitch + 30
    s.arrow(rx + 120, top - 20, rx + 8, top - 20)
    s.text(rx + 128, top - 16, 'short end: goes up through the S3-Zero, soldered on top', 13)
    s.arrow(rx + 120, top + 12, rx + 8, top + 12)
    s.text(rx + 128, top + 16, 'plastic: the board rests on it', 13)
    s.arrow(rx + 120, top + 70, rx + 8, top + 70)
    s.text(rx + 128, top + 74, 'long end: goes down into the breadboard', 13)
    s.text(x0 + 4.5 * pitch, top + 128, 'Side view of a 9-pin strip', 12, 'middle', MUTED)

    # The 40-pin strip from above, with the snap points.
    y, p2, xs = 350, 19, 90
    groups = [(9, 'board 1, left row'), (9, 'board 1, right row'), (9, 'board 2 (optional)'),
              (9, 'board 2 (optional)'), (4, 'spare')]
    k = 0
    s.text(xs, y - 26, 'The 40-pin strip from above: snap it at the red lines', 13, weight='bold')
    for n, label in groups:
        gx = xs + k * p2
        s.add(f'<rect x="{gx + 1}" y="{y - 9}" width="{n * p2 - 2}" height="18" rx="2" fill="{PLASTIC}"/>')
        for m in range(n):
            s.add(f'<rect x="{gx + m * p2 + p2 / 2 - 3}" y="{y - 3}" width="6" height="6" fill="{PIN}"/>')
        s.text(gx + n * p2 / 2, y + 28, label, 11, 'middle', MUTED)
        k += n
        if k < 40:
            sx = xs + k * p2
            s.add(f'<line x1="{sx}" y1="{y - 16}" x2="{sx}" y2="{y + 14}" stroke="{RED}" stroke-width="2" '
                  'stroke-dasharray="3 2"/>')
    s.lines(xs, y + 58, ['To snap: grip the pins on each side of the gap with two pliers (or pliers and fingers) and bend.',
                         'It breaks cleanly between pins. Count twice, snap once.'], 13, fill=MUTED)
    s.save('header-pins.svg')


def strips_in_breadboard():
    s = Svg(960, 520, 'Step: two 9-pin strips in columns c and g, rows 1 to 9')
    s.heading('Strips into the breadboard', 'Long ends down. Push firmly until the plastic touches the breadboard.')
    b = Breadboard(70, 130, pitch=24, rows=12)
    b.draw(s, numbers='both')
    b.highlight(s, 'abcde', 4, 4, GREEN, 0.22)
    b.strip(s, 'c', 1, 9)
    b.strip(s, 'g', 1, 9)
    s.badge(b.x('c'), b.top() - 14, 1, ORANGE)
    s.badge(b.x('g'), b.top() - 14, 2, ORANGE)
    yd = b.y(11)
    s.arrow(b.x('c') + 30, yd, b.x('g') - 2, yd, BLUE, 1.4, 7)
    s.arrow(b.x('g') - 30, yd, b.x('c') + 2, yd, BLUE, 1.4, 7)
    s.badge((b.x('c') + b.x('g')) / 2, yd, 3, BLUE)
    s.badge(b.x('e') + 1.0 * b.p, b.y(4), 4, GREEN)

    x, y = 590, 130
    y = s.numbered(x, y, 1, ['Strip 1 in column c, rows 1 to 9.'], ORANGE) + 14
    y = s.numbered(x, y, 2, ['Strip 2 in column g, rows 1 to 9.'], ORANGE) + 14
    y = s.numbered(x, y, 3, ['Six holes apart: exactly the distance',
                             'between the S3-Zero’s two pin rows.'], BLUE) + 14
    y = s.numbered(x, y, 4, ['Each pin is now joined to the other four',
                             'holes in its row (green, for row 4).',
                             'Holes a and b stay free for wires later;',
                             'd and e end up under the board.'], GREEN) + 14
    s.lines(x, y + 10, ['Both strips must line up with the same rows:',
                        'count the holes from row 1 on each side.'], 13, fill=MUTED)
    s.save('strips-in-breadboard.svg')


def board_on_strips():
    s = Svg(960, 600, 'Side view: the S3-Zero resting on the header strips, soldered on top')
    s.heading('The S3-Zero on top, seen from the side',
              'Components face up, USB-C toward row 1. Each short pin end comes up through a hole at the board’s edge.')
    mm = 20                      # drawn at 20 px per mm
    surf = 380                   # breadboard surface
    cxl, cxr = 150, 150 + 15.24 * mm
    mid = (cxl + cxr) / 2
    # Breadboard, with the metal clip slot under each pin
    s.add(f'<rect x="40" y="{surf}" width="{cxr - cxl + 240:.0f}" height="150" fill="{BB_BODY}" stroke="{BB_EDGE}"/>')
    for cx in (cxl, cxr):
        s.add(f'<rect x="{cx - 9:.1f}" y="{surf}" width="18" height="135" fill="#ddd5c3"/>')
        s.add(f'<rect x="{cx - 5:.1f}" y="{surf - 2.5 * mm:.1f}" width="10" height="{2.5 * mm + 6 * mm:.1f}" '
              f'fill="{PIN}" stroke="{PIN_EDGE}"/>')  # long end, through the plastic, into the breadboard
        s.add(f'<rect x="{cx - 1.25 * mm:.1f}" y="{surf - 2.5 * mm:.1f}" width="{2.5 * mm:.1f}" '
              f'height="{2.5 * mm:.1f}" fill="{PLASTIC}"/>')
    pcb_bottom = surf - 2.5 * mm
    pcb_top = pcb_bottom - 1.0 * mm
    s.add(f'<rect x="{mid - 9 * mm:.1f}" y="{pcb_top:.1f}" width="{18 * mm:.1f}" height="{1.0 * mm:.1f}" '
          f'fill="{PCB}" stroke="{PCB_EDGE}"/>')
    s.add(f'<rect x="{mid - 4 * mm:.1f}" y="{pcb_top - 1.6 * mm:.1f}" width="{8 * mm:.1f}" height="{1.6 * mm:.1f}" '
          f'rx="2" fill="#9aa1a9" stroke="#6b7179"/>')  # the module's metal can
    s.text(mid, pcb_top - 0.55 * mm, 'chip under a metal cover', 12, 'middle', '#222')
    for cx in (cxl, cxr):
        s.add(f'<rect x="{cx - 5:.1f}" y="{pcb_top - 2.2 * mm:.1f}" width="10" height="{2.2 * mm:.1f}" fill="{PIN}" '
              f'stroke="{PIN_EDGE}"/>')  # short end above the board
        w, h = 0.95 * mm, 1.2 * mm
        s.add(f'<path d="M {cx - w:.1f} {pcb_top:.1f} Q {cx - 7:.1f} {pcb_top - 5:.1f} {cx - 5:.1f} {pcb_top - h:.1f} '
              f'L {cx + 5:.1f} {pcb_top - h:.1f} Q {cx + 7:.1f} {pcb_top - 5:.1f} {cx + w:.1f} {pcb_top:.1f} Z" '
              f'fill="{SOLDER}" stroke="{SOLDER_EDGE}"/>')

    # Numbered pointers to the parts
    bx = cxr + 95
    parts = [(1, ORANGE, pcb_top - 60, (cxr + 14, pcb_top - 14)),
             (2, INK, pcb_top + 0.5 * mm, (cxr + 0.6 * mm + 6, pcb_top + 0.5 * mm)),
             (3, INK, surf - 1.25 * mm, (cxr + 1.25 * mm + 4, surf - 1.25 * mm)),
             (4, INK, surf + 70, (cxr + 8, surf + 70))]
    for n, color, by, (tx, ty) in parts:
        s.arrow(bx - 12, by, tx, ty, color, 1.4, 8)
        s.badge(bx, by, n, color)
    s.arrow(cxl - 80, pcb_top - 60, cxl - 14, pcb_top - 14, ORANGE, 1.4, 8)
    s.badge(cxl - 92, pcb_top - 60, 1, ORANGE)

    x, y = 600, 140
    y = s.numbered(x, y, 1, ['Solder here, on top: a small cone', 'where each short end comes through.'], ORANGE) + 14
    y = s.numbered(x, y, 2, ['The S3-Zero, components up.'], INK) + 14
    y = s.numbered(x, y, 3, ['Black plastic spacer: the board', 'rests flat on it.'], INK) + 14
    y = s.numbered(x, y, 4, ['Long ends in the breadboard hold', 'everything straight while you solder.'], INK) + 14
    s.lines(40, surf + 185, ['Seen from one end of the board, looking along the pin rows: each pin you see is the first of its row of nine.'],
            12, fill=MUTED)
    s.save('board-on-strips.svg')


def _joint_panel(s, x, y, kind):
    """Small side view of one or two joints for the 'what joints look like' row."""
    w = 150
    s.add(f'<rect x="{x}" y="{y + 60}" width="{w}" height="12" fill="{PCB}" stroke="{PCB_EDGE}"/>')
    pins = [x + w / 2] if kind != 'bridge' else [x + w / 2 - 22, x + w / 2 + 22]
    for px in pins:
        s.add(f'<rect x="{px - 3}" y="{y + 18}" width="6" height="70" fill="{PIN}" stroke="{PIN_EDGE}"/>')
        s.add(f'<rect x="{px - 14}" y="{y + 57}" width="28" height="4" fill="{COPPER}"/>')
    if kind == 'good':
        px = pins[0]
        s.add(f'<path d="M {px - 15} {y + 60} Q {px - 5} {y + 55} {px - 3} {y + 30} L {px + 3} {y + 30} '
              f'Q {px + 5} {y + 55} {px + 15} {y + 60} Z" fill="{SOLDER}" stroke="{SOLDER_EDGE}"/>')
        s.add(f'<path d="M {px - 9} {y + 55} Q {px - 5} {y + 50} {px - 4} {y + 40}" fill="none" stroke="#fff" '
              'stroke-width="1.5"/>')
    elif kind == 'ball':
        px = pins[0]
        s.add(f'<circle cx="{px}" cy="{y + 40}" r="12" fill="{SOLDER}" stroke="{SOLDER_EDGE}"/>')
        s.text(px + 22, y + 58, 'gap', 10, fill=RED)
    elif kind == 'cold':
        px = pins[0]
        s.add(f'<path d="M {px - 16} {y + 60} L {px - 13} {y + 50} L {px - 9} {y + 53} L {px - 7} {y + 40} '
              f'L {px - 3} {y + 42} L {px - 2} {y + 32} L {px + 3} {y + 34} L {px + 6} {y + 44} L {px + 10} {y + 42} '
              f'L {px + 13} {y + 52} L {px + 16} {y + 60} Z" fill="#9b9ea3" stroke="#6b6e73"/>')
    elif kind == 'bridge':
        a, b = pins
        s.add(f'<path d="M {a - 15} {y + 60} Q {a - 8} {y + 34} {a} {y + 34} Q {(a + b) / 2} {y + 44} {b} {y + 34} '
              f'Q {b + 8} {y + 34} {b + 15} {y + 60} Z" fill="{SOLDER}" stroke="{SOLDER_EDGE}"/>')
    elif kind == 'little':
        px = pins[0]
        s.add(f'<path d="M {px - 10} {y + 60} Q {px - 4} {y + 58} {px - 3} {y + 54} L {px + 3} {y + 54} '
              f'Q {px + 4} {y + 58} {px + 10} {y + 60} Z" fill="{SOLDER}" stroke="{SOLDER_EDGE}"/>')
    return w


def solder_joint():
    s = Svg(960, 640, 'How to solder one joint, and what good and bad joints look like')
    s.heading('Soldering one joint', 'Heat the pad and the pin, then let the solder flow into the joint. About 3 seconds in all.')
    # Close-up
    pcb_y, px = 230, 360
    s.add(f'<rect x="170" y="{pcb_y}" width="380" height="24" fill="{PCB}" stroke="{PCB_EDGE}"/>')
    s.add(f'<rect x="{px - 30}" y="{pcb_y - 5}" width="60" height="5" fill="{COPPER}"/>')
    s.add(f'<rect x="{px - 34}" y="{pcb_y + 24}" width="68" height="30" fill="{PLASTIC}"/>')
    s.add(f'<rect x="{px - 6}" y="{pcb_y - 62}" width="12" height="150" fill="{PIN}" stroke="{PIN_EDGE}"/>')
    s.add(f'<path d="M {px - 28} {pcb_y - 5} Q {px - 10} {pcb_y - 10} {px - 6} {pcb_y - 40} L {px + 6} {pcb_y - 40} '
          f'Q {px + 10} {pcb_y - 10} {px + 28} {pcb_y - 5} Z" fill="{SOLDER}" stroke="{SOLDER_EDGE}"/>')
    # Iron from the upper left, tip touching pad and pin
    s.add(f'<line x1="190" y1="95" x2="{px - 34}" y2="{pcb_y - 30}" stroke="#80868e" stroke-width="22" '
          'stroke-linecap="round"/>')
    s.add(f'<line x1="{px - 40}" y1="{pcb_y - 36}" x2="{px - 13}" y2="{pcb_y - 9}" stroke="#5b6168" '
          'stroke-width="9" stroke-linecap="round"/>')
    s.text(205, 80, 'iron', 13, 'middle', MUTED)
    # Solder wire from the upper right
    s.add(f'<line x1="540" y1="110" x2="{px + 14}" y2="{pcb_y - 14}" stroke="{SOLDER}" stroke-width="7" '
          'stroke-linecap="round"/>')
    s.text(548, 104, 'solder', 13, 'start', MUTED)
    s.text(px + 36, pcb_y + 18, 'pad', 12, 'start', '#f2f2f2')
    s.text(px + 12, pcb_y - 50, 'pin', 12, 'start', MUTED)
    s.badge(px - 62, pcb_y - 6, 1, ORANGE)
    s.badge(px + 52, pcb_y - 40, 2, ORANGE)
    s.badge(px + 46, pcb_y - 8, 3, ORANGE)

    x, y = 615, 110
    y = s.numbered(x, y, 1, ['Touch the tip to the pad AND the pin', 'together. Count to one.'], ORANGE) + 14
    y = s.numbered(x, y, 2, ['Feed solder into the joint from the', 'other side, not onto the tip. It melts',
                             'and flows around the pin: about 1 s.'], ORANGE) + 14
    y = s.numbered(x, y, 3, ['Take the solder away first, then the', 'iron. Keep still for 2 s while it sets.'], ORANGE) + 14
    s.lines(x, y + 6, ['Wipe the tip on the sponge every few joints', 'and keep a little fresh solder on it.'], 13, fill=MUTED)

    # What joints look like
    y0 = 360
    s.text(40, y0, 'What joints look like, and the fix', 16, weight='bold')
    kinds = [('good', 'Good', GREEN, ['Shiny cone, pad covered,', 'pin outline visible.', 'Move on.']),
             ('ball', 'Ball', RED, ['Pad wasn’t hot. Heat pad', 'and pin together, add a', 'little solder.']),
             ('cold', 'Cold', RED, ['Dull and grainy. Reheat', 'until it flows; flux', 'helps.']),
             ('bridge', 'Bridge', RED, ['Joins two pins. Drag the', 'clean tip between them,', 'or use wick.']),
             ('little', 'Too little', RED, ['Pad not covered.', 'Add a bit more solder.'])]
    for i, (kind, name, color, fix) in enumerate(kinds):
        px0 = 40 + i * 182
        _joint_panel(s, px0, y0 + 10, kind)
        s.text(px0 + 75, y0 + 125, name, 14, 'middle', color, 'bold')
        s.lines(px0 + 75, y0 + 145, fix, 12, anchor='middle', fill=INK)
    s.save('solder-joint.svg')


def touch_test():
    s = Svg(960, 500, 'Touch test: a wire from GND to every GPIO row, then from 3V3 to any GPIO row')
    s.heading('The touch test', 'One jumper wire. The sketch says which pins answered; the LED flashes green each time.')
    panels = [(40, 'Part 1: wire end fixed in b2 (GND)', ['Push the free end into each GPIO row in turn:',
                                                           'rows 4–9 on the left (holes a or b),',
                                                           'rows 1–9 on the right (holes h, i or j).'], 2),
              (500, 'Part 2: move the fixed end to b3 (3V3)', ['Then touch the free end to any one',
                                                               'GPIO row, for example a6.',
                                                               'That proves the 3V3 joint.'], 3)]
    for ox, title, notes, fixed_row in panels:
        b = Breadboard(ox + 40, 130, pitch=20, rows=11)
        b.draw(s, numbers='left')
        b.s3_zero(s)
        b.wire(s, b.hole('b', fixed_row), b.hole('a', 6), INK, bend=-62)
        # Never row 1
        hx, hy = b.hole('a', 1)
        s.add(f'<circle cx="{hx}" cy="{hy}" r="8" fill="none" stroke="{RED}" stroke-width="2"/>')
        s.add(f'<line x1="{hx - 5}" y1="{hy - 5}" x2="{hx + 5}" y2="{hy + 5}" stroke="{RED}" stroke-width="2"/>'
              f'<line x1="{hx - 5}" y1="{hy + 5}" x2="{hx + 5}" y2="{hy - 5}" stroke="{RED}" stroke-width="2"/>')
        s.text(b.left(), b.bottom() + 28, title, 14, 'start', INK, 'bold')
        s.lines(b.left(), b.bottom() + 50, notes, 13)
    s.lines(40, 478, ['✖ in red: row 1 is 5V. Never put the wire there: with its other end on GND it shorts the USB power.'],
            13, fill=RED)
    s.save('touch-test.svg')


def mic_headers():
    s = Svg(960, 430, 'INMP441 mic: pins in from the chip side, so the sound hole faces up')
    s.heading('Which way up the mic goes', 'The mic hears through a small hole in its board. That side faces up, away from the breadboard.')
    mm = 16
    surf = 330
    cxl, cxr = 190, 190 + 10 * mm
    s.add(f'<rect x="70" y="{surf}" width="400" height="80" fill="{BB_BODY}" stroke="{BB_EDGE}"/>')
    for cx in (cxl, cxr):
        s.add(f'<rect x="{cx - 4}" y="{surf - 2.5 * mm}" width="8" height="{2.5 * mm + 5 * mm}" fill="{PIN}" '
              f'stroke="{PIN_EDGE}"/>')
        s.add(f'<rect x="{cx - 1.25 * mm}" y="{surf - 2.5 * mm}" width="{2.5 * mm}" height="{2.5 * mm}" fill="{PLASTIC}"/>')
    pcb_bottom = surf - 2.5 * mm
    pcb_top = pcb_bottom - 1.0 * mm
    mx = (cxl + cxr) / 2
    x0, x1 = mx - 7 * mm, mx + 7 * mm
    s.add(f'<rect x="{x0}" y="{pcb_top}" width="{mx - 5 - x0}" height="{1.0 * mm}" fill="#1b4fa0" stroke="#0f2f63"/>')
    s.add(f'<rect x="{mx + 5}" y="{pcb_top}" width="{x1 - mx - 5}" height="{1.0 * mm}" fill="#1b4fa0" stroke="#0f2f63"/>')
    s.add(f'<rect x="{mx - 2 * mm}" y="{pcb_bottom}" width="{4 * mm}" height="{0.9 * mm}" fill="#555" stroke="#333"/>')
    for cx in (cxl, cxr):
        s.add(f'<rect x="{cx - 4}" y="{pcb_top - 2 * mm}" width="8" height="{2 * mm}" fill="{PIN}" stroke="{PIN_EDGE}"/>')
        s.add(f'<path d="M {cx - 13} {pcb_top} Q {cx - 5} {pcb_top - 3} {cx - 4} {pcb_top - 15} L {cx + 4} '
              f'{pcb_top - 15} Q {cx + 5} {pcb_top - 3} {cx + 13} {pcb_top} Z" fill="{SOLDER}" stroke="{SOLDER_EDGE}"/>')
    for k in range(3):
        s.add(f'<path d="M {mx - 14 + k * 14} {pcb_top - 70} q 4 10 0 20 q -4 10 0 20" fill="none" stroke="{BLUE}" '
              'stroke-width="1.5"/>')
    s.arrow(mx, pcb_top - 26, mx, pcb_top - 2, BLUE, 1.6, 8)
    s.badge(mx + 50, pcb_top - 50, 1, BLUE)
    s.arrow(mx, surf + 34, mx, pcb_bottom + 0.9 * mm + 4, INK, 1.4, 7)
    s.badge(mx, surf + 46, 2, INK)
    s.badge(cxr + 34, pcb_top - 16, 3, ORANGE)
    x, y = 480, 120
    y = s.numbered(x, y, 1, ['Sound hole on top, open to the air.'], BLUE) + 12
    y = s.numbered(x, y, 2, ['The mic chip sits underneath,', 'over the hole, facing the breadboard.'], INK) + 12
    y = s.numbered(x, y, 3, ['Pins go in from the chip side;', 'solder on the hole side, on top.'], ORANGE) + 12
    s.lines(x, y + 8, ['Six pins in two rows of three. The labels are usually',
                       'SCK, WS, L/R on one side and SD, VDD, GND on the',
                       'other: check the printing on yours. VDD and GND sit',
                       'side by side, so look hard for a bridge there.'], 13, fill=MUTED)
    s.save('mic-headers.svg')


def breadboard_map():
    s = Svg(960, 650, 'Breadboard map: ESP32-S3-Zero on the breadboard, with every header pin and its planned use')
    s.text(462, 34, 'Breadboard map: ESP32-S3-Zero, top view', 20, 'middle', weight='bold')
    s.text(462, 58, 'USB-C toward row 1. The pin rows are 0.6 in apart: left row in column c, right row in column g.',
           13, 'middle', MUTED)
    s.text(462, 78, 'Free holes for wires: a to b on the left, h to j on the right.', 13, 'middle', MUTED)
    colors = {'power': RED, 'gnd': INK, 'amp': BLUE, 'mic': GREEN, 'ctrl': ORANGE, 'later': PURPLE, 'spare': GREY}
    left = [('5V  ← diode ← 5V rail (battery)', 'power'), ('GND', 'gnd'), ('3V3 → mic VDD', 'power'),
            ('GPIO1  push-to-talk button', 'ctrl'), ('GPIO2  battery sense (exp 14)', 'later'),
            ('GPIO3  spare (strapping pin)', 'spare'), ('GPIO4  amp BCLK', 'amp'), ('GPIO5  amp LRC', 'amp'),
            ('GPIO6  amp DIN', 'amp')]
    right = [('GPIO43 (TX)  spare', 'spare'), ('GPIO44 (RX)  spare', 'spare'), ('GPIO13  amp SD (optional)', 'amp'),
             ('GPIO12  red LED (optional)', 'ctrl'), ('GPIO11  green LED (optional)', 'ctrl'),
             ('GPIO10  power latch (exp 14)', 'later'), ('GPIO9  mic SD', 'mic'), ('GPIO8  mic WS', 'mic'),
             ('GPIO7  mic SCK', 'mic')]
    b = Breadboard(262, 160, pitch=24, rows=14)
    b.draw(s)
    for i, (label, group) in enumerate(left):
        yy = b.y(i + 1)
        s.add(f'<line x1="214" y1="{yy}" x2="{b.left() + 6:.1f}" y2="{yy}" stroke="{colors[group]}" '
              'stroke-width="1" stroke-dasharray="2 3" opacity="0.7"/>')
        s.text(208, yy + 4, label, 13, 'end', colors[group])
    for i, (label, group) in enumerate(right):
        yy = b.y(i + 1)
        s.add(f'<line x1="{b.right() - 6:.1f}" y1="{yy}" x2="706" y2="{yy}" stroke="{colors[group]}" '
              'stroke-width="1" stroke-dasharray="2 3" opacity="0.7"/>')
        s.text(712, yy + 4, label, 13, 'start', colors[group])
    b.s3_zero(s)
    b.wire(s, b.hole('b', 2), b.hole('a', 6))
    ny = b.bottom() + 30
    s.add(f'<text x="40" y="{ny}" font-size="13" fill="{INK}"><tspan font-weight="bold">Experiment 04 touch test:</tspan> '
          'black wire fixed in the GND row (b2); its free end goes into each GPIO row in turn (row 6 shown).</text>')
    s.add(f'<text x="40" y="{ny + 22}" font-size="13" fill="{INK}">Then move the fixed end from b2 to the 3V3 row (b3) '
          f'and touch any GPIO row. <tspan fill="{RED}" font-weight="bold">Never touch the 5V row (row 1).</tspan></text>')
    s.text(40, ny + 44, 'Rails: left + is 5 V from the battery power module (amp, and the S3-Zero through a diode); '
           'right + is 3V3 (mic). Both − rails are GND. See power.md.', 13, fill=MUTED)
    s.text(40, ny + 64, 'Pin order from Waveshare’s pinout: check it against the labels printed on your board.',
           13, fill=MUTED)
    lx, ly = 40, ny + 98
    for key, text in [('power', 'power'), ('gnd', 'ground'), ('amp', 'amp (I2S out)'), ('mic', 'mic (I2S in)'),
                      ('ctrl', 'button / LEDs'), ('later', 'battery, power (exp 14)'), ('spare', 'spare')]:
        s.add(f'<rect x="{lx}" y="{ly - 10}" width="12" height="12" rx="2" fill="{colors[key]}"/>')
        s.text(lx + 18, ly, text, 12, fill='#333')
        lx += 18 + len(text) * 6.6 + 30
    s.save('breadboard-map.svg')


CELL, CELL_EDGE, METAL, METAL_EDGE = '#2f6fb3', '#1d4a7a', '#c9ccd1', '#8a8f96'
MODULE, MODULE_EDGE = '#1e3550', '#0e1c2c'


def _cell(s, x, y, w, h, plus_up):
    """One 18650 cell standing up: body, + nub at one end, flat − at the other."""
    s.add(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="5" fill="{CELL}" stroke="{CELL_EDGE}"/>')
    nub_y = y - 6 if plus_up else y + h
    s.add(f'<rect x="{x + w * 0.3:.1f}" y="{nub_y:.1f}" width="{w * 0.4:.1f}" height="6" rx="1.5" fill="{METAL}" '
          f'stroke="{METAL_EDGE}"/>')
    plus_y, minus_y = (y + 22, y + h - 10) if plus_up else (y + h - 10, y + 22)
    s.text(x + w / 2, plus_y, '+', 18, 'middle', '#fff', 'bold')
    s.text(x + w / 2, minus_y, '−', 18, 'middle', '#fff', 'bold')
    s.text(x + w / 2, y + h / 2 + 5, '3.7 V', 13, 'middle', '#dbe8f6')


def _spring(s, x, y1, y2):
    """A coil spring between y1 and y2, centred on x (drawn as a zigzag)."""
    n = 6
    pts = [(x, y1)] + [(x + (9 if i % 2 else -9), y1 + (y2 - y1) * (i + 0.5) / n) for i in range(n)] + [(x, y2)]
    s.add('<polyline points="' + ' '.join(f'{px:.1f},{py:.1f}' for px, py in pts) + f'" fill="none" '
          f'stroke="{METAL_EDGE}" stroke-width="2.2"/>')


def _plate(s, x, y, w):
    s.add(f'<rect x="{x - w / 2:.1f}" y="{y - 2:.1f}" width="{w:.1f}" height="4" fill="{METAL}" stroke="{METAL_EDGE}"/>')


def _route(s, pts, color, width=4, r=8, dots=True):
    """A wire along a polyline with rounded corners, with a dot at each end."""
    d = f'M {pts[0][0]:.1f} {pts[0][1]:.1f}'
    for i in range(1, len(pts) - 1):
        (x0, y0), (x1, y1), (x2, y2) = pts[i - 1], pts[i], pts[i + 1]
        l1, l2 = math.hypot(x1 - x0, y1 - y0), math.hypot(x2 - x1, y2 - y1)
        k1, k2 = min(r, l1 / 2) / l1, min(r, l2 / 2) / l2
        d += (f' L {x1 - (x1 - x0) * k1:.1f} {y1 - (y1 - y0) * k1:.1f}'
              f' Q {x1:.1f} {y1:.1f} {x1 + (x2 - x1) * k2:.1f} {y1 + (y2 - y1) * k2:.1f}')
    d += f' L {pts[-1][0]:.1f} {pts[-1][1]:.1f}'
    s.add(f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{width}" stroke-linecap="round" '
          'stroke-linejoin="round"/>')
    if dots:
        for px, py in (pts[0], pts[-1]):
            s.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{width + 0.5:.1f}" fill="{color}"/>')


def _barrel_plug(s, x, y, scale=1.0, cable=True):
    """A 5.5 x 2.1 mm DC plug, side view, pointing left: metal sleeve, then the black body."""
    k = scale
    s.add(f'<rect x="{x:.1f}" y="{y - 9 * k:.1f}" width="{34 * k:.1f}" height="{18 * k:.1f}" rx="2" fill="{METAL}" '
          f'stroke="{METAL_EDGE}"/>')
    s.add(f'<rect x="{x + 34 * k:.1f}" y="{y - 14 * k:.1f}" width="{46 * k:.1f}" height="{28 * k:.1f}" rx="5" '
          f'fill="{PLASTIC}"/>')
    if cable:
        s.add(f'<rect x="{x + 80 * k:.1f}" y="{y - 5 * k:.1f}" width="{22 * k:.1f}" height="{10 * k:.1f}" rx="3" '
              f'fill="{PLASTIC}"/>')
    return x + 102 * k


def _polarity_symbol(s, x, y):
    """The centre-positive symbol: − ( • + """
    s.text(x, y + 6, '−', 18, 'middle', INK, 'bold')
    s.add(f'<line x1="{x + 7}" y1="{y}" x2="{x + 24}" y2="{y}" stroke="{INK}" stroke-width="2"/>')
    s.add(f'<path d="M {x + 40} {y - 13} A 13 13 0 1 0 {x + 40} {y + 13}" fill="none" stroke="{INK}" stroke-width="2"/>')
    s.add(f'<circle cx="{x + 36}" cy="{y}" r="4" fill="{INK}"/>')
    s.add(f'<line x1="{x + 36}" y1="{y}" x2="{x + 60}" y2="{y}" stroke="{INK}" stroke-width="2"/>')
    s.text(x + 70, y + 6, '+', 18, 'middle', INK, 'bold')


def battery_pack():
    s = Svg(960, 640, 'The battery pack: two 18650 cells in series, about 7.4 V, into the power module')
    s.heading('The battery pack', 'Two 18650 cells in series make about 7.4 V. The power module turns that into a steady 5 V.')
    # Holder seen from above, cells standing in it
    hx, hy, cw, ch = 70, 168, 58, 210
    slot = cw + 26
    s.add(f'<rect x="{hx}" y="{hy - 26}" width="{2 * slot + 12}" height="{ch + 52}" rx="8" fill="{PLASTIC}"/>')
    c1x, c2x = hx + 6 + (slot - cw) / 2, hx + 6 + slot + (slot - cw) / 2
    _cell(s, c1x, hy, cw, ch, True)
    _cell(s, c2x, hy, cw, ch, False)
    _plate(s, c1x + cw / 2, hy - 8, cw * 0.7)                      # + plate, cell 1, top
    _spring(s, c1x + cw / 2, hy + ch + 2, hy + ch + 20)             # spring, cell 1, bottom
    _spring(s, c2x + cw / 2, hy - 20, hy - 2)                       # spring, cell 2, top
    _plate(s, c2x + cw / 2, hy + ch + 8, cw * 0.7)                  # + plate, cell 2, bottom
    s.add(f'<line x1="{c1x + cw / 2:.1f}" y1="{hy + ch + 21:.1f}" x2="{c2x + cw / 2:.1f}" y2="{hy + ch + 21:.1f}" '
          f'stroke="{METAL}" stroke-width="3"/>')                    # the link inside the holder
    s.text(hx + slot + 6, hy + ch + 46, 'joined inside the holder', 11, 'middle', MUTED)
    # Leads out of the top end
    top = hy - 26
    _route(s, [(c1x + cw / 2, hy - 8), (c1x + cw / 2, top - 30), (hx + 2 * slot + 60, top - 30)], RED, 4, dots=False)
    _route(s, [(c2x + cw / 2, hy - 20), (c2x + cw / 2, top - 14), (hx + 2 * slot + 60, top - 14)], INK, 4, dots=False)
    s.text(hx + 2 * slot + 66, top - 26, 'red: +', 12, 'start', RED, 'bold')
    s.text(hx + 2 * slot + 66, top - 10, 'black: −', 12, 'start', INK, 'bold')
    s.badge(hx - 18, hy + 20, 1, ORANGE)
    s.badge(hx + 2 * slot + 142, top - 22, 2, BLUE)

    x, y = 300, 188
    y = s.numbered(x, y, 1, ['Flat end (−) against the spring.', 'Follow the + and − marks moulded',
                             'into the holder: the two cells point', 'opposite ways.'], ORANGE) + 14
    y = s.numbered(x, y, 2, ['Meter on DC volts, red probe on the', 'red wire, black on black:'], BLUE) + 4
    y = s.lines(x + 20, y, ['7.0 to 8.4 V: series. Good.'], 13, fill=GREEN, weight='bold')
    y = s.lines(x + 20, y, ['About 3.7 to 4.2 V: parallel. The', 'module can’t use it: stop here.'], 13, fill=RED) + 14
    y = s.numbered(x, y, 3, ['The two wires must never touch:', 'an 18650 can push over 10 A into', 'a short. Load the cells last.'],
                   RED) + 14

    # Right column: getting the wires into the module's round socket
    rx = 610
    s.text(rx, 120, 'Into the module’s round socket', 15, 'start', INK, 'bold')
    _barrel_plug(s, rx, 160)
    s.text(rx + 120, 156, '5.5 × 2.1 mm plug', 13)
    s.text(rx + 120, 174, 'centre positive:', 13, fill=MUTED)
    _polarity_symbol(s, rx + 238, 169)
    y = 222
    s.text(rx, y, 'A. Your holder ends in a round plug', 13, 'start', INK, 'bold')
    y = s.lines(rx, y + 20, ['Plug it in. Done.'], 13) + 14
    s.text(rx, y, 'B. Bare red and black wires', 13, 'start', INK, 'bold')
    # Screw-terminal plug: plug on the left, green terminal block with two screws
    by = y + 34
    _barrel_plug(s, rx, by, 0.8, cable=False)
    tb = rx + 64
    s.add(f'<rect x="{tb}" y="{by - 15}" width="40" height="30" rx="3" fill="#2f9e5a" stroke="#1d6b3c"/>')
    for k, (sign, color) in enumerate((('+', RED), ('−', INK))):
        sx = tb + 11 + k * 18
        s.add(f'<circle cx="{sx}" cy="{by}" r="6" fill="{METAL}" stroke="{METAL_EDGE}"/>'
              f'<line x1="{sx - 4}" y1="{by}" x2="{sx + 4}" y2="{by}" stroke="{METAL_EDGE}" stroke-width="1.5"/>')
        s.text(sx, by - 20, sign, 13, 'middle', color, 'bold')
        _route(s, [(sx, by + 15), (sx, by + 34 + k * 8), (tb + 70, by + 34 + k * 8)], color, 3.5, dots=False)
    y = s.lines(tb + 84, by - 4, ['A screw-terminal plug: red', 'under +, black under −.', 'Tighten, then tug.'], 13) + 22
    y = max(y, by + 60)
    s.text(rx, y, 'C. Or solder one on', 13, 'start', INK, 'bold')
    y = s.lines(rx, y + 20, ['A 9 V battery clip that ends in a round plug', 'works: cut the clip off, join red to red and',
                             'black to black. Cells out of the holder first;', 'tape each joint on its own.'], 13) + 14
    s.lines(rx, y, ['First time, check the plug: red probe inside the', 'hole, black on the outside metal. A minus sign',
                    'means red and black are swapped.'], 13, fill=MUTED)

    s.lines(40, 586, ['Charge the cells only in a Li-ion (4.2 V) charger. Recharge when the pack reads 7.0 V '
                      '(3.5 V a cell);', 'never let it fall below 6.0 V. Nothing on the breadboard switches off by '
                      'itself, so switch the module off when you stop.'], 13, fill=RED)
    s.save('battery-pack.svg')


def _cut_board(s, b, cut_top, cut_bottom):
    """Breadboard body with torn edges, so one drawing can show both ends of a long board."""
    p = b.p
    x1, x2 = b.left(), b.right()
    y1 = b.y(b.first) - (0.8 if cut_top else 1.2) * p
    y2 = b.y(b.last()) + (1.35 if cut_bottom else 1.4) * p
    xs = [x1 + i * (x2 - x1) / 24 for i in range(25)]
    top = [(x, y1 + (4 if i % 2 else -4)) for i, x in enumerate(xs)] if cut_top else [(x1, y1), (x2, y1)]
    bot = [(x, y2 + (4 if i % 2 else -4)) for i, x in enumerate(xs)][::-1] if cut_bottom else [(x2, y2), (x1, y2)]
    pts = top + bot
    s.add('<polygon points="' + ' '.join(f'{px:.1f},{py:.1f}' for px, py in pts) + f'" fill="{BB_BODY}" '
          f'stroke="{BB_EDGE}"/>')
    cx = (b.x('e') + b.x('f')) / 2
    s.add(f'<rect x="{cx - 0.9 * p:.1f}" y="{y1 + 6:.1f}" width="{1.8 * p:.1f}" height="{y2 - y1 - 12:.1f}" '
          f'fill="{BB_CHANNEL}"/>')
    for col in ('L+', 'L-', 'R-', 'R+'):
        color = RED if col.endswith('+') else BLUE
        s.add(f'<line x1="{b.x(col):.1f}" y1="{y1 + 8:.1f}" x2="{b.x(col):.1f}" y2="{y2 - 8:.1f}" stroke="{color}" '
              'stroke-width="1.5" opacity="0.5"/>')
    return y1, y2


def _diode(s, a, b, p):
    """A 1N4007 lying between two holes, stripe toward hole b."""
    (x1, y1), (x2, y2) = a, b
    s.add(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{METAL_EDGE}" stroke-width="2.5"/>')
    for px, py in (a, b):
        s.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="3" fill="{METAL_EDGE}"/>')
    mx, my = (x1 + x2) / 2, (y1 + y2) / 2
    w, h = 1.25 * p, 0.62 * p
    ang = math.degrees(math.atan2(y2 - y1, x2 - x1))
    s.add(f'<g transform="translate({mx:.1f} {my:.1f}) rotate({ang:.1f})">'
          f'<rect x="{-w / 2:.1f}" y="{-h / 2:.1f}" width="{w:.1f}" height="{h:.1f}" rx="3" fill="#1b1b1b"/>'
          f'<rect x="{w / 2 - 0.26 * p:.1f}" y="{-h / 2:.1f}" width="{0.15 * p:.1f}" height="{h:.1f}" fill="#d8d8d8"/></g>')


def power_setup():
    s = Svg(960, 940, 'Battery power on the breadboard: the power module at the far end, the S3-Zero at row 1')
    s.heading('Battery power on the breadboard',
              'The module goes at the far end, away from the S3-Zero’s USB-C. Rows 13 to 50 are left out of the drawing.')
    p = 21
    near = Breadboard(86, 132, pitch=p, rows=12, first=1)
    _cut_board(s, near, False, True)
    near.draw(s, numbers='both', letters=False, body=False)
    fs = max(9, round(p * 0.42))
    for col in 'abcdefghij':
        s.text(near.x(col), near.y(12) + 0.95 * p, col, fs + 1, 'middle', '#9a917c')
    far = Breadboard(86, near.y(12) + 3.9 * p, pitch=p, rows=13, first=51)
    fy1, fy2 = _cut_board(s, far, True, False)
    far.draw(s, numbers='both', letters=False, signs=False, body=False)

    # The power module over the far end, hanging past it
    mx1, mx2 = far.x('L+') - 0.55 * p, far.x('R-') + 0.55 * p
    my1, my2 = far.y(55) - 0.5 * p, fy2 + 1.3 * p
    s.add(f'<rect x="{mx1:.1f}" y="{my1:.1f}" width="{mx2 - mx1:.1f}" height="{my2 - my1:.1f}" rx="5" fill="{MODULE}" '
          f'stroke="{MODULE_EDGE}"/>')
    for col in ('L+', 'L-', 'R-', 'R+'):
        # Elegoo MB V2: outer pins are −, inner pins are +, whatever the stripes say.
        sign = '+' if col in ('L-', 'R+') else '−'
        for r in (61, 62):
            px, py = far.x(col), far.y(r)
            s.add(f'<rect x="{px - 4:.1f}" y="{py - 4:.1f}" width="8" height="8" fill="{PIN}" stroke="{PIN_EDGE}"/>')
        s.text(far.x(col), far.y(60) + 4, sign, 15, 'middle', '#ff8a8a' if sign == '+' else '#8fc1ff', 'bold')
    s.text((mx1 + mx2) / 2, far.y(56) + 5, 'power module (Elegoo MB V2)', 14, 'middle', '#fff', 'bold')
    # Jumpers: left on 5V, right off
    for side, jx in (('L', far.x('b')), ('R', far.x('i'))):
        ys = [far.y(57.6) + k * 0.62 * p for k in range(3)]
        for yy in ys:
            s.add(f'<rect x="{jx - 3:.1f}" y="{yy - 3:.1f}" width="6" height="6" fill="{PIN}"/>')
        s.text(jx - 11 if side == 'L' else jx + 11, ys[0] + 4, '5V', 10, 'end' if side == 'L' else 'start', '#dfe6ee')
        s.text(jx - 11 if side == 'L' else jx + 11, ys[2] + 4, '3.3V', 10, 'end' if side == 'L' else 'start', '#dfe6ee')
        if side == 'L':
            s.add(f'<rect x="{jx - 6:.1f}" y="{ys[0] - 6:.1f}" width="12" height="{ys[1] - ys[0] + 12:.1f}" rx="2" '
                  f'fill="#f2c200" stroke="#9c7d00"/>')
        else:
            s.text(jx - 11, ys[1] + 4, 'OFF', 11, 'end', '#ffd34d', 'bold')
    # Switch, LED, socket, USB along the far edge
    swx, swy = (mx1 + mx2) / 2 - 0.4 * p, my2 - 1.5 * p
    s.add(f'<rect x="{swx - 16:.1f}" y="{swy - 9:.1f}" width="32" height="18" rx="2" fill="#e8e8e8" stroke="#999"/>'
          f'<rect x="{swx - 14:.1f}" y="{swy - 7:.1f}" width="12" height="14" rx="1.5" fill="#333"/>')
    s.text(swx, swy - 14, 'on/off', 11, 'middle', '#dfe6ee')
    s.add(f'<circle cx="{swx + 34:.1f}" cy="{swy:.1f}" r="4.5" fill="#33dd66" stroke="#0e7a33"/>')
    s.text(swx + 34, swy - 14, 'LED', 11, 'middle', '#dfe6ee')
    jack_x = far.x('b')
    s.add(f'<rect x="{jack_x - 0.75 * p:.1f}" y="{my2 - 1.6 * p:.1f}" width="{1.5 * p:.1f}" height="{2.0 * p:.1f}" '
          f'rx="3" fill="#111"/>')
    s.add(f'<circle cx="{jack_x:.1f}" cy="{my2 + 0.1 * p:.1f}" r="{0.42 * p:.1f}" fill="#444"/>')
    usb_x = far.x('i')
    s.add(f'<rect x="{usb_x - 0.65 * p:.1f}" y="{my2 - 1.6 * p:.1f}" width="{1.3 * p:.1f}" height="{1.9 * p:.1f}" '
          f'fill="{METAL}" stroke="{METAL_EDGE}"/>')
    s.text(usb_x + 0.9 * p, my2 + 0.9 * p, 'USB socket: leave it empty', 12, 'start', MUTED)

    # Plug, cable, battery pack
    plug_y = my2 + 0.4 * p
    s.add(f'<rect x="{jack_x - 0.35 * p:.1f}" y="{plug_y:.1f}" width="{0.7 * p:.1f}" height="{1.6 * p:.1f}" rx="3" '
          f'fill="{PLASTIC}"/>')
    pack_x, pack_y = jack_x + 1.6 * p, plug_y + 3.0 * p
    _route(s, [(jack_x - 3, plug_y + 1.6 * p), (jack_x - 3, pack_y + 18), (pack_x, pack_y + 18)], RED, 3.5, dots=False)
    _route(s, [(jack_x + 3, plug_y + 1.6 * p), (jack_x + 3, pack_y + 40), (pack_x, pack_y + 40)], INK, 3.5, dots=False)
    s.add(f'<rect x="{pack_x:.1f}" y="{pack_y:.1f}" width="190" height="58" rx="6" fill="{PLASTIC}"/>')
    for k in range(2):
        s.add(f'<rect x="{pack_x + 10:.1f}" y="{pack_y + 7 + k * 23:.1f}" width="170" height="20" rx="4" fill="{CELL}"/>')
    s.text(pack_x + 95, pack_y + 80, '2 × 18650 in series: 7.0 to 8.4 V', 12, 'middle', MUTED)

    # The S3-Zero end: diode, GND wire, 3V3 wire
    near.s3_zero(s)
    _diode(s, near.hole('L-', 1), near.hole('a', 1), p)
    _route(s, [near.hole('a', 2), near.hole('L+', 2)], INK, 3.5)
    _route(s, [near.hole('b', 3), (near.x('b'), near.y(10.5)), (near.x('R+'), near.y(10.5)), near.hole('R+', 11)],
           ORANGE, 3.5)

    # Split rails: a short bridge across the middle of each
    gy = (near.y(12) + far.y(51)) / 2
    ga, gb = near.y(12) + 1.0 * p, far.y(51) - 0.5 * p
    for col in ('L+', 'L-', 'R-', 'R+'):
        color = RED if col.endswith('+') else BLUE
        x = near.x(col)
        s.add(f'<path d="M {x:.1f} {ga:.1f} C {x - 0.6 * p:.1f} {gy - 0.3 * p:.1f}, {x - 0.6 * p:.1f} '
              f'{gy + 0.3 * p:.1f}, {x:.1f} {gb:.1f}" fill="none" stroke="{color}" stroke-width="2.5" '
              'stroke-dasharray="4 3"/>')

    # Badges on the drawing
    s.badge(jack_x - 1.1 * p, plug_y + 1.0 * p, 1, INK)
    s.badge(mx2 + 0.1 * p, far.y(56), 2, INK)
    s.badge(far.x('b') - 2.6 * p, far.y(58.2), 3, RED)
    s.badge(far.x('i') + 2.9 * p, far.y(58.2), 4, PURPLE)
    s.badge(near.right() + 0.3 * p, gy, 5, GREY)
    s.badge(near.x('L-') - 1.6 * p + 4, near.y(2.6), 6, INK)
    s.badge(near.x('L+') - 1.5 * p, near.y(1) - 0.2 * p, 7, RED)
    s.badge(near.x('R-') + 1.1 * p, near.y(11), 8, ORANGE)

    x, y = 545, 132
    y = s.numbered(x, y, 1, ['Battery pack into the module’s round socket.'], INK) + 12
    y = s.numbered(x, y, 2, ['Power module at the far end. Its outer pin is −', 'and inner pin is +. Covers the last rows: leave',
                             'them empty. Switch it off while you wire.'], INK) + 12
    y = s.numbered(x, y, 3, ['Left jumper on 5V: the left inner rail (the module\'s', '+) becomes 5 V, for the amp and the S3-Zero.'], RED) + 12
    y = s.numbered(x, y, 4, ['Right jumper OFF. The right + rail is for the', 'S3-Zero’s 3.3 V, so the module must stay off it.'],
                   PURPLE) + 12
    y = s.numbered(x, y, 5, ['Rails with a gap in the middle? Bridge each of', 'the four with a short wire, or the S3-Zero end',
                             'gets no power.'], GREY) + 12
    y = s.numbered(x, y, 6, ['GND: a2 to the left outer rail (the module\'s −).', 'Both outer rails are linked by the module: ground.'], INK) + 12
    y = s.numbered(x, y, 7, ['Diode: left inner rail (module\'s +) to a1 (5V), stripe', 'toward a1. The S3-Zero runs from the battery,',
                             'and the battery and USB can’t feed each other.'], RED) + 12
    y = s.numbered(x, y, 8, ['3V3: b3 to the right + rail, for the mic later.'], ORANGE) + 12
    s.lines(x, y + 10, ['With the diode in, USB can stay plugged in or not:', 'no rewiring between desk and battery.'],
            13, fill=MUTED)
    s.save('power-setup.svg')


if __name__ == '__main__':
    battery_pack()
    power_setup()
    breadboard_basics()
    header_pins()
    strips_in_breadboard()
    board_on_strips()
    solder_joint()
    touch_test()
    mic_headers()
    breadboard_map()
