# Draws docs/breadboard-s3-zero.svg: top view of the S3-Zero on the breadboard.
# Run: python3 docs/make_breadboard_svg.py docs/breadboard-s3-zero.svg
import sys
P = 24                      # one 0.1" hole pitch in px
ROW1_Y = 160
ROWS = 14
COL = {'a': 330, 'b': 354, 'c': 378, 'd': 402, 'e': 426,          # left half
       'f': 498, 'g': 522, 'h': 546, 'i': 570, 'j': 594}           # 0.3" channel between e and f
RAIL_L = (262, 286)          # left rails: +, -
RAIL_R = (638, 662)          # right rails: -, +
W, H = 960, 650

def y(row): return ROW1_Y + (row - 1) * P

COLORS = {'power': '#d62828', 'gnd': '#222222', 'amp': '#1d6fd1', 'mic': '#16a05a',
          'ctrl': '#e07a00', 'later': '#7b4fb8', 'spare': '#8a8a8a'}
LEFT = [  # board pin, label, group
  ('5V',  '5V (USB) → amp VIN', 'power'),
  ('GND', 'GND', 'gnd'),
  ('3V3', '3V3 → mic VDD', 'power'),
  ('1',   'GPIO1  push-to-talk button', 'ctrl'),
  ('2',   'GPIO2  battery sense (exp 14)', 'later'),
  ('3',   'GPIO3  spare (strapping pin)', 'spare'),
  ('4',   'GPIO4  amp BCLK', 'amp'),
  ('5',   'GPIO5  amp LRC', 'amp'),
  ('6',   'GPIO6  amp DIN', 'amp'),
]
RIGHT = [
  ('TX', 'GPIO43 (TX)  spare', 'spare'),
  ('RX', 'GPIO44 (RX)  spare', 'spare'),
  ('13', 'GPIO13  amp SD (optional)', 'amp'),
  ('12', 'GPIO12  red LED (optional)', 'ctrl'),
  ('11', 'GPIO11  green LED (optional)', 'ctrl'),
  ('10', 'GPIO10  power latch (exp 14)', 'later'),
  ('9',  'GPIO9  mic SD', 'mic'),
  ('8',  'GPIO8  mic WS', 'mic'),
  ('7',  'GPIO7  mic SCK', 'mic'),
]

o = []
add = o.append
add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
    'font-family="Helvetica, Arial, sans-serif">')
add('<title>Breadboard map: ESP32-S3-Zero on the breadboard, with every header pin and its planned use</title>')
add(f'<rect width="{W}" height="{H}" fill="#ffffff"/>')
add('<text x="462" y="34" font-size="20" font-weight="bold" text-anchor="middle" fill="#222">'
    'Breadboard map: ESP32-S3-Zero, top view</text>')
add('<text x="462" y="58" font-size="13" text-anchor="middle" fill="#555">'
    'USB-C toward row 1. The pin rows are 0.6 in apart: left row in column c, right row in column g.</text>')
add('<text x="462" y="78" font-size="13" text-anchor="middle" fill="#555">'
    'Free holes for wires: a to b on the left, h to j on the right.</text>')

# Breadboard body
top, bottom = y(1) - 30, y(ROWS) + 34
add(f'<rect x="240" y="{top}" width="444" height="{bottom - top}" rx="10" fill="#f3efe6" stroke="#cfc6b3"/>')
add(f'<rect x="{COL["e"] + 14}" y="{top + 4}" width="{COL["f"] - COL["e"] - 28}" height="{bottom - top - 8}" '
    'fill="#e4ddcc"/>')  # centre channel
# Rails
for x, kind in ((RAIL_L[0], '+'), (RAIL_L[1], '-'), (RAIL_R[0], '-'), (RAIL_R[1], '+')):
    col = '#d62828' if kind == '+' else '#1d6fd1'
    add(f'<line x1="{x}" y1="{top + 8}" x2="{x}" y2="{bottom - 8}" stroke="{col}" stroke-width="1.5" opacity="0.5"/>')
    for r in range(1, ROWS + 1):
        add(f'<rect x="{x - 3}" y="{y(r) - 3}" width="6" height="6" rx="1" fill="#6b6455"/>')
    add(f'<text x="{x}" y="{top - 6}" font-size="13" font-weight="bold" text-anchor="middle" fill="{col}">{kind}</text>')
# Holes, row numbers, column letters
for r in range(1, ROWS + 1):
    for c, x in COL.items():
        add(f'<rect x="{x - 3}" y="{y(r) - 3}" width="6" height="6" rx="1" fill="#6b6455"/>')
    add(f'<text x="{COL["a"] - 16}" y="{y(r) + 4}" font-size="10" text-anchor="end" fill="#9a917c">{r}</text>')
    add(f'<text x="{COL["j"] + 16}" y="{y(r) + 4}" font-size="10" fill="#9a917c">{r}</text>')
for c, x in COL.items():
    add(f'<text x="{x}" y="{bottom - 10}" font-size="11" text-anchor="middle" fill="#9a917c">{c}</text>')

# Leader lines and labels (drawn before the board so the board sits on top)
for i, (pin, label, group) in enumerate(LEFT):
    yy = y(i + 1)
    add(f'<line x1="214" y1="{yy}" x2="{RAIL_L[0] - 12}" y2="{yy}" stroke="{COLORS[group]}" stroke-width="1" '
        'stroke-dasharray="2 3" opacity="0.7"/>')
    add(f'<text x="208" y="{yy + 4}" font-size="13" text-anchor="end" fill="{COLORS[group]}">{label}</text>')
for i, (pin, label, group) in enumerate(RIGHT):
    yy = y(i + 1)
    add(f'<line x1="{RAIL_R[1] + 12}" y1="{yy}" x2="706" y2="{yy}" stroke="{COLORS[group]}" stroke-width="1" '
        'stroke-dasharray="2 3" opacity="0.7"/>')
    add(f'<text x="712" y="{yy + 4}" font-size="13" fill="{COLORS[group]}">{label}</text>')

# The S3-Zero: 18 x 23.5 mm, pins on 0.1 in pitch, rows 0.6 in apart
cx = (COL['c'] + COL['g']) / 2
bw, bl = 18 / 2.54 * P, 23.5 / 2.54 * P
by0 = (y(1) + y(9)) / 2 - bl / 2
add(f'<rect x="{cx - 44}" y="{by0 - 22}" width="88" height="30" rx="5" fill="#b8bcc2" stroke="#7d828a"/>')  # USB-C
add(f'<text x="{cx}" y="{by0 - 7}" font-size="11" text-anchor="middle" fill="#333">USB-C</text>')
add(f'<rect x="{cx - bw / 2}" y="{by0}" width="{bw}" height="{bl}" rx="6" fill="#1f3b2d" stroke="#0f2219" '
    '/>')
add(f'<rect x="{cx - 26}" y="{by0 + 70}" width="52" height="52" rx="3" fill="#30343a" stroke="#555"/>')  # module can
add(f'<text x="{cx}" y="{by0 + 92}" font-size="10" text-anchor="middle" fill="#cfd3d8">ESP32-S3</text>')
add(f'<text x="{cx}" y="{by0 + 106}" font-size="10" text-anchor="middle" fill="#cfd3d8">Zero</text>')
for side, pins, x, anchor, dx in (('L', LEFT, COL['c'], 'start', 10), ('R', RIGHT, COL['g'], 'end', -10)):
    for i, (pin, label, group) in enumerate(pins):
        yy = y(i + 1)
        add(f'<circle cx="{x}" cy="{yy}" r="6" fill="#d9b24c" stroke="#8a6d1f"/>')
        add(f'<text x="{x + dx}" y="{yy + 4}" font-size="11" text-anchor="{anchor}" fill="#f2f2f2">{pin}</text>')

# Touch-test wire for Experiment 04: fixed in the GND row (b2), free end into a GPIO row (a6 shown)
gx, gy = COL['b'], y(2)
tx, ty = COL['a'], y(6)
add(f'<path d="M {gx} {gy} C {gx - 70} {gy + 10}, {tx - 70} {ty - 10}, {tx} {ty}" fill="none" stroke="#222" '
    'stroke-width="4" stroke-linecap="round"/>')
add(f'<circle cx="{gx}" cy="{gy}" r="5" fill="#222"/><circle cx="{tx}" cy="{ty}" r="5" fill="#222"/>')

# Notes
ny = bottom + 30
add(f'<text x="40" y="{ny}" font-size="13" fill="#222"><tspan font-weight="bold">Experiment 04 touch test:</tspan> '
    'black wire fixed in the GND row (b2); its free end goes into each GPIO row in turn (row 6 shown).</text>')
add(f'<text x="40" y="{ny + 22}" font-size="13" fill="#222">Then move the fixed end from b2 to the 3V3 row (b3) and '
    'touch any GPIO row. <tspan fill="#d62828" font-weight="bold">Never touch the 5V row (row 1).</tspan></text>')
add(f'<text x="40" y="{ny + 44}" font-size="13" fill="#555">Rails: left pair 5V and GND (amp side), right pair 3V3 and '
    'GND (mic side), wired in Experiments 05 and 07.</text>')
add(f'<text x="40" y="{ny + 64}" font-size="13" fill="#555">Pin order from Waveshare\u2019s pinout: check it against the '
    'labels printed on your board.</text>')
# Legend
lx, ly = 40, ny + 98
items = [('power', 'power'), ('gnd', 'ground'), ('amp', 'amp (I2S out)'), ('mic', 'mic (I2S in)'),
         ('ctrl', 'button / LEDs'), ('later', 'battery, power (exp 14)'), ('spare', 'spare')]
for key, text in items:
    add(f'<rect x="{lx}" y="{ly - 10}" width="12" height="12" rx="2" fill="{COLORS[key]}"/>')
    add(f'<text x="{lx + 18}" y="{ly}" font-size="12" fill="#333">{text}</text>')
    lx += 18 + len(text) * 6.6 + 30
add('</svg>')
open(sys.argv[1], 'w').write('\n'.join(o) + '\n')
