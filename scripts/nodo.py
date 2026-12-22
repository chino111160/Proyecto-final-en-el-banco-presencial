"""Consola del nodo TR-01 (PLC 14): le pone la hora sola y deja escribir ordenes.

Uso:      python scripts\\nodo.py            (o python scripts\\nodo.py COM4)
Ordenes:  nivel 15 | estado | enviar | salir
El banco no tiene DS3231: si el PLC se reinicia pierde la hora y este script
se la vuelve a poner.
"""
import sys
import threading
import time

import serial

puerto = sys.argv[1] if len(sys.argv) > 1 else "COM3"
s = serial.Serial()
s.port, s.baudrate, s.timeout = puerto, 115200, 0.3
s.dtr = s.rts = False          # abrir sin reiniciar la placa
s.open()


def poner_hora():
    s.write(f"hora {int(time.time())}\n".encode())


def leer():
    while s.is_open:
        try:
            linea = s.readline().decode("utf-8", "replace").strip()
        except (serial.SerialException, TypeError):
            return
        if linea:
            print(time.strftime("%H:%M:%S"), linea, flush=True)
            # Tras un reinicio se repite al terminar la union: la orden enviada
            # durante el arranque espera en el puerto y deja el reloj atrasado.
            if "Union OTAA completada" in linea:
                poner_hora()


threading.Thread(target=leer, daemon=True).start()
time.sleep(2)
poner_hora()
for orden in sys.stdin:
    orden = orden.strip()
    if orden == "salir":
        break
    if orden:
        s.write((orden + "\n").encode())
s.close()
