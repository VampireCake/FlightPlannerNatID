# Pravi setup/picture.bmp, sliku lijevo u prozorima instalacije: karta Evrope i ruta Sarajevo - Stockholm.
# Pokretanje iz foldera projekta:  python tools/make_setup_picture.py   (treba paket pillow)
import math
from PIL import Image, ImageDraw

WIDTH, HEIGHT = 250, 483                # tacna velicina na ekranu od 125%, na ostalim je Windows prilagodi
S = 4                                   # crta se 4 puta vece, pa smanji, da linije budu glatke
# Windows Installer grubo smanjuje slike i pri tome kvari prelaze. Zato su tri osnovne boje bliske i nema preliva.
SEA, LAND, BORDER = (0x60, 0x26, 0x82), (0x78, 0x3C, 0x9C), (0x68, 0x2C, 0x8A)
OUTBOUND, RETURN = (255, 255, 255, 255), (255, 163, 72, 255)


def mercator(lat):
    return math.degrees(math.log(math.tan(math.pi / 4 + math.radians(lat) / 2)))


def point(lon, lat):
    scale = WIDTH / 24
    return (lon - 6) * scale * S, (mercator(65.5) - mercator(lat)) * scale * S


def layer():
    return Image.new("RGBA", (WIDTH * S, HEIGHT * S), (0, 0, 0, 0))


def curve(a, b, bend):
    middle = ((a[0] + b[0]) / 2 + bend * S, (a[1] + b[1]) / 2)
    steps = [i / 120 for i in range(121)]
    return [tuple((1 - t) ** 2 * p + 2 * t * (1 - t) * m + t * t * q for p, m, q in zip(a, middle, b)) for t in steps]


picture = Image.new("RGBA", (WIDTH * S, HEIGHT * S), SEA)

# Karta iz istih podataka koje koristi aplikacija
draw = ImageDraw.Draw(picture)
for line in open("res/data/europe.txt", encoding="utf-8"):
    if line.startswith("P "):
        values = [float(v) for v in line.split()[2:]]
        shape = [point(lon, lat) for lon, lat in zip(values[::2], values[1::2])]
        draw.polygon(shape, fill=LAND)
        draw.line(shape + shape[:1], fill=BORDER, width=S)

# Polazak je puna linija, a povratak isprekidana, kao na karti u aplikaciji
home, city = point(18.41, 43.86), point(18.07, 59.33)
route = layer()
draw = ImageDraw.Draw(route)
back = curve(city, home, 80)
for i in range(0, 120, 6):
    draw.line(back[i:i + 4], fill=RETURN, width=3 * S, joint="curve")
there = curve(home, city, -80)
draw.line(there, fill=OUTBOUND, width=3 * S, joint="curve")
for x, y in (home, city):
    draw.ellipse([x - 7 * S, y - 7 * S, x + 7 * S, y + 7 * S], fill=RETURN, outline=OUTBOUND, width=3 * S)

# Avion na sredini polaska, okrenut u smjeru leta
half = [(0, -20), (2.6, -15), (3, -6), (19, 5), (19, 9), (3, 4), (2.2, 13), (7, 17), (7, 20), (0, 18)]
(x, y), (ax, ay), (bx, by) = there[60], there[58], there[62]
angle = math.atan2(by - ay, bx - ax) + math.pi / 2
plane = [(x + (px * math.cos(angle) - py * math.sin(angle)) * S, y + (px * math.sin(angle) + py * math.cos(angle)) * S)
         for px, py in half + [(-px, py) for px, py in reversed(half)]]
draw.polygon(plane, fill=OUTBOUND, outline=SEA)
picture.alpha_composite(route)

picture = picture.resize((WIDTH, HEIGHT), Image.LANCZOS)
icon = Image.open("res/appIcon/winApp.ico").convert("RGBA").resize((70, 70), Image.LANCZOS)
picture.alpha_composite(icon, (20, 20))
picture.convert("RGB").save("setup/picture.bmp")
