# -*- coding: utf-8 -*-
"""Diagrama de cableado del banco presencial (SVG), con el mismo estilo que el de la variante virtual.

Uso:  python generar_cableado.py   ->  ../cableado_banco_presencial.svg
Autor: Efraín Adolfo Alvarado Plasencia
"""
from pathlib import Path
from xml.sax.saxutils import escape

W, H = 1800, 1880
AZUL_OSC, NAR = "#0b2a55", "#e8590c"
C = {"rojo": "#d32f2f", "negro": "#222222", "marron": "#8d5524", "azul": "#1e88e5", "eth": "#1d4ed8",
     "usb": "#333333", "rele": "#2e8b57", "i2c": "#7b4fb0", "boton": "#c99400", "radio": "#c62828", "ant": "#555555"}

out = []
marcas = []


def rect(x, y, w, h, fill="#fff", stroke=AZUL_OSC, sw=2, rx=10):
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')


def text(x, y, t, size=14, color="#333", bold=False, anchor="start"):
    out.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{"bold" if bold else "normal"}" '
               f'text-anchor="{anchor}">{escape(t)}</text>')


def pin(x, y, label="", dx=0, dy=0, anchor="middle"):
    marcas.append(f'<circle cx="{x}" cy="{y}" r="6.5" fill="#fff" stroke="{AZUL_OSC}" stroke-width="2.5"/>')
    if label:
        marcas.append(f'<text x="{x + dx}" y="{y + dy}" font-size="13" fill="#333" font-weight="bold" text-anchor="{anchor}">{escape(label)}</text>')


def cable(pts, color, n=None, pos=None, puesto=False, punteado=False):
    """puesto=True -> discontinuo: ya viene puesto en el banco."""
    d = "M " + " L ".join(f"{x},{y}" for x, y in pts)
    dash = ' stroke-dasharray="11 7"' if puesto else (' stroke-dasharray="2 8" stroke-linecap="round"' if punteado else "")
    out.append(f'<path d="{d}" fill="none" stroke="{C[color]}" stroke-width="4.5"{dash}/>')
    if n is not None:
        num(pos[0], pos[1], n, puesto, marcas)


def num(x, y, n, hueco=False, dest=None, r=14):
    dest = out if dest is None else dest
    fill, col = ("#fff", NAR) if hueco else (NAR, "#fff")
    dest.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}" stroke="{NAR}" stroke-width="2.5"/>')
    dest.append(f'<text x="{x}" y="{y + 5}" font-size="14" fill="{col}" font-weight="bold" text-anchor="middle">{n}</text>')


# ------------------------------------------------------------ cabecera y paneles
rect(0, 0, W, H, "#fff", "none", 0, 0)
text(30, 42, "Cableado del banco presencial (rótulo 3): qué hace cada cable", 28, AZUL_OSC, True)
text(30, 70, "Proyecto PF · tal como se probó en el laboratorio el 21-12-2026 · línea continua = lo conectas tú · "
             "discontinua = ya viene puesto en el banco · punteada = radio", 16, "#555")
rect(20, 90, 590, 860, "#eef3fa", "#8ea9c9", 2, 14)
text(40, 120, "ESTACIÓN DE BOMBEO EB-01 · cable", 19, AZUL_OSC, True)
rect(640, 90, 500, 860, "#f6f6f6", "#aaaaaa", 2, 14)
text(660, 120, "PC, RED Y PASARELA", 19, AZUL_OSC, True)
rect(1190, 90, 590, 860, "#eef3fa", "#8ea9c9", 2, 14)
text(1210, 120, "ESTACIÓN DEL TANQUE TR-01 · radio", 19, AZUL_OSC, True)

# ------------------------------------------------------------ EB-01
rect(40, 140, 240, 80)
text(160, 172, "FUENTE 24 V CC · 5 A", 16, AZUL_OSC, True, "middle")
text(160, 192, "Delixi CDKN-S120-24", 13, "#444", False, "middle")
rect(200, 330, 380, 330)
text(385, 455, "CONTROLLINO MEGA", 18, AZUL_OSC, True, "middle")
text(385, 478, "PLC de bombeo · 192.168.10.11", 14, "#444", False, "middle")
text(385, 498, "Modbus TCP 502, unidad 1", 14, "#444", False, "middle")
rect(40, 760, 200, 110, "#fff2cc", "#bf8f00")
text(140, 790, "PRESIÓN SIMULADA", 15, "#7a5b00", True, "middle")
text(140, 815, "sin potenciómetro:", 13, "#444", False, "middle")
text(140, 835, "monitor serie, en bar", 13, "#444", False, "middle")
text(140, 855, "(ej.: 8.5 y Enter)", 13, "#444", False, "middle")
rect(260, 760, 170, 110)
text(345, 810, "PULSADORES", 15, AZUL_OSC, True, "middle")
text(345, 832, "verdes, en el panel", 13, "#444", False, "middle")
rect(445, 760, 150, 110)
text(475, 800, "bomba", 13, "#444", False, "middle")
text(555, 800, "alarma", 13, "#444", False, "middle")
text(520, 830, "sin carga: mira", 12, "#666", False, "middle")
text(520, 848, "pilotos D0 y D2", 12, "#666", False, "middle")

cable([(90, 220), (90, 370), (200, 370)], "rojo", 1, (90, 265), puesto=True)
cable([(150, 220), (150, 420), (200, 420)], "negro", 2, (150, 265), puesto=True)
for i, (x, lab) in enumerate(((285, "I16"), (345, "I17"), (405, "I18"))):
    cable([(x, 660), (x, 760)], "boton", 3 + i, (x, 712), puesto=True)
    pin(x, 660, lab, 0, -14)
    pin(x, 760)
for i, (x, lab) in enumerate(((475, "R0"), (555, "R1"))):
    cable([(x, 660), (x, 760)], "rele", 6 + i, (x, 712), puesto=True)
    pin(x, 660, lab, 0, -14)
    pin(x, 760)
cable([(500, 330), (500, 200), (740, 200)], "eth", 8, (625, 200), puesto=True)
cable([(400, 330), (400, 270), (665, 270), (665, 470), (720, 470)], "usb", 9, (665, 370))
pin(90, 220, "+24", -12, 20, "end")
pin(150, 220, "0V", 14, 20, "start")
pin(200, 370, "+24V", 12, 5, "start")
pin(200, 420, "0V", 12, 5, "start")
pin(500, 330, "ETH", 0, 24)
pin(400, 330, "USB", 0, 24)

# ------------------------------------------------------------ PC, red y pasarela
rect(740, 160, 300, 80)
text(890, 196, "SWITCH DEL BANCO", 15, AZUL_OSC, True, "middle")
text(890, 217, "8 puertos · 6, 7 y 8 libres", 13, "#444", False, "middle")
rect(720, 340, 340, 250)
text(890, 372, "PC · 192.168.10.1", 17, AZUL_OSC, True, "middle")
for i, t in enumerate(("Arduino IDE (programar y monitor)", "UaExpert", "Docker: opcua-py, Node-RED,",
                       "broker, ChirpStack, Odoo", "Wi-Fi: solo para Internet")):
    text(890, 420 + i * 24, t, 14, "#444", False, "middle")
rect(730, 690, 320, 90)
text(890, 728, "PASARELA HT-M7603", 16, AZUL_OSC, True, "middle")
text(890, 750, "IP fija 192.168.10.70 → PC, UDP 1700", 13, "#444", False, "middle")
cable([(890, 340), (890, 240)], "eth", 10, (890, 290))
cable([(1050, 735), (1105, 735), (1105, 200), (1040, 200)], "eth", 11, (1105, 620), puesto=True)
cable([(890, 780), (890, 850)], "ant", 12, (890, 812), puesto=True)
out.append('<circle cx="890" cy="855" r="10" fill="#555"/>')
text(890, 888, "antena de la pasarela", 14, "#333", True, "middle")
pin(740, 200, "p1-5", 12, -12, "start")
pin(890, 240, "p6", 14, 20, "start")
pin(1040, 200, "p1-5", -10, -12, "end")
pin(890, 340)
pin(720, 470, "USB 1", 12, 5, "start")
pin(1060, 470, "USB 2", -12, 5, "end")
pin(890, 780)
pin(1050, 735)

# ------------------------------------------------------------ TR-01
rect(1580, 140, 180, 80)
text(1670, 170, "+24 V y 0 V", 15, AZUL_OSC, True, "middle")
text(1670, 190, "(misma fuente)", 13, "#444", False, "middle")
rect(1240, 340, 520, 320)
text(1500, 462, "ESP32 PLC 14 (V4) + LoRa", 18, AZUL_OSC, True, "middle")
text(1500, 485, "nodo LoRaWAN clase A · US915 sub-banda 2", 14, "#444", False, "middle")
text(1500, 505, "transmite solo por radio", 14, "#444", False, "middle")
rect(1225, 760, 240, 110, "#fff2cc", "#bf8f00")
text(1345, 790, "NIVEL SIMULADO", 15, "#7a5b00", True, "middle")
text(1345, 815, "sin potenciómetro:", 13, "#444", False, "middle")
text(1345, 835, "monitor serie", 13, "#444", False, "middle")
text(1345, 855, "(ej.: nivel 15 y Enter)", 13, "#444", False, "middle")
rect(1500, 760, 260, 110, "#f6f6f6", "#aaaaaa")
text(1630, 795, "SIN RELOJ DS3231", 16, AZUL_OSC, True, "middle")
text(1630, 820, "el banco no lo tiene: la hora", 13, "#444", False, "middle")
text(1630, 840, "la pone scripts/nodo.py por USB", 13, "#444", False, "middle")

cable([(1620, 220), (1620, 340)], "rojo", 13, (1620, 280), puesto=True)
cable([(1710, 220), (1710, 340)], "negro", 14, (1710, 280), puesto=True)
cable([(1060, 470), (1240, 470)], "usb", 15, (1198, 470))
cable([(1330, 340), (1330, 250)], "ant", 16, (1330, 297), puesto=True)
out.append('<circle cx="1330" cy="244" r="10" fill="#555"/>')
text(1350, 240, "antena corta, rótulo «LORA»", 14, "#333", True)
text(1350, 260, "puesta: no la quites", 13, "#c62828", True)
pin(1620, 220)
pin(1710, 220)
pin(1620, 340, "+24V", 0, 24)
pin(1710, 340, "0V", 0, 24)
pin(1240, 470, "USB", 12, 5, "start")
pin(1330, 340, "SMA", 0, 24)
text(1745, 560, "Ethernet enchufado al switch:", 12, "#777", False, "end")
text(1745, 577, "el programa no lo usa", 12, "#777", False, "end")

# radio
cable([(905, 855), (1165, 855), (1165, 244), (1318, 244)], "radio", punteado=True)
text(1035, 842, "radio LoRaWAN 915 MHz", 14, C["radio"], True, "middle")
out.extend(marcas)

# ------------------------------------------------------------ lista cable por cable
rect(20, 970, 1760, 890, "#fff", "#8ea9c9", 2, 14)
text(40, 1002, "Cable por cable", 19, AZUL_OSC, True)

EB = [
    (1, True, "Fuente +24 V → Controllino +24V", "ya cableado por la regleta"),
    (2, True, "Fuente 0 V → Controllino 0V", "referencia común"),
    (3, True, "Pulsador MARCHA → I16", "al pulsar, el monitor serie muestra orden=1"),
    (4, True, "Pulsador PARO → I17", "al pulsar, orden=0"),
    (5, True, "Pulsador REARME → I18", "libera la alarma solo con 6,9 bar o menos"),
    (6, True, "Relé R0 → regleta (sin carga)", "bomba: clic y LED R0; piloto D0"),
    (7, True, "Relé R1 → regleta (sin carga)", "alarma: clic y LED R1; piloto D2"),
    (8, True, "Controllino ETH → switch", "cable blanco rotulado CONTROLLINO"),
    (9, False, "Controllino USB-B → PC", "cargar el programa y escribir la presión"),
]
RED = [
    (10, False, "PC (puerto Ethernet) → switch, p6", "el PC queda en 192.168.10.1/24"),
    (11, True, "Pasarela HT-M7603 → switch", "con IP fija 192.168.10.70"),
    (12, True, "Antena de la pasarela", "ya puesta"),
]
TR = [
    (13, True, "+24 V → ESP32 PLC 14", "ya cableado"),
    (14, True, "0 V → ESP32 PLC 14", "ya cableado"),
    (15, False, "ESP32 PLC 14 USB → PC", "cargar el programa; nivel con scripts/nodo.py"),
    (16, True, "Antena 915 MHz → SMA «LORA»", "ya puesta; sin antena el módulo se daña"),
]


def columna(x, titulo, filas):
    text(x, 1036, titulo, 13, "#555", True)
    y = 1068
    for n, hueco, t, nota in filas:
        num(x + 18, y + 4, n, hueco, r=15)
        text(x + 46, y, t, 15, AZUL_OSC, True)
        if nota:
            text(x + 46, y + 21, nota, 13.5, "#444")
        y += 57
    return y


columna(40, "EB-01 (izquierda)", EB)
y = columna(650, "PC, RED Y PASARELA (centro)", RED)
text(650, y + 8, "Sin cable: el nodo y la pasarela se hablan por radio.", 13.5, C["radio"], True)

by = y + 50
rect(650, by, 500, 250, "#fff2cc", "#bf8f00", 2, 10)
text(668, by + 30, "Antes de energizar y al probar", 16, "#7a5b00", True)
for i, t in enumerate(("• Antenas atornilladas (nodo y pasarela).",
                       "• No conectes nada en A0 ni en I0.7:",
                       "   presión y nivel van simulados.",
                       "• Presión: dispara con 8.1 o más;",
                       "   rearma (I18) con 6.9 o menos.",
                       "• Si una placa se reinicia: 3,0 bar y 50 %,",
                       "   y el nodo pierde la hora.")):
    text(668, by + 60 + i * 27, t, 14, "#333")

columna(1210, "TR-01 (derecha)", TR)
text(40, 1800, "Número relleno = cable que conectas tú · número hueco = ya viene en el banco.", 13.5, "#555")
text(40, 1824, "Colores: azul oscuro = Ethernet · negro = USB y 0 V · rojo = +24 V · verde = relés · amarillo = pulsadores.", 13.5, "#555")

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" '
       f'font-family="Segoe UI, Arial, sans-serif">\n' + "\n".join(out) + "\n</svg>\n")
destino = Path(__file__).resolve().parent.parent / "cableado_banco_presencial.svg"
destino.write_text(svg, encoding="utf-8")
print(destino)
