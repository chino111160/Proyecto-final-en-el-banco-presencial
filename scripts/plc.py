"""Lector/escritor Modbus TCP mínimo para el Controllino (reemplazo de mbpoll; no necesita librerías).

Autor: Efraín Adolfo Alvarado Plasencia.

    python scripts/plc.py                 lee los registros 0-5 cada segundo (Ctrl+C para salir)
    python scripts/plc.py 1               escribe 1 en el registro 4 (orden de la bomba), función 6
    python scripts/plc.py 0               escribe 0 en el registro 4

Úsalo con la pasarela OPC UA detenida: el Controllino atiende un cliente a la vez.
"""
import socket
import struct
import sys
import time

PLC = ("192.168.10.11", 502)
UNIDAD = 1


def recibir(s, n):
    datos = b""
    while len(datos) < n:
        parte = s.recv(n - len(datos))
        if not parte:
            raise ConnectionError("el PLC cerró la conexión")
        datos += parte
    return datos


def pedir(s, tid, pdu):
    s.sendall(struct.pack(">HHHB", tid, 0, len(pdu) + 1, UNIDAD) + pdu)
    cabecera = recibir(s, 7)
    cuerpo = recibir(s, struct.unpack(">H", cabecera[4:6])[0] - 1)
    if cuerpo[0] & 0x80:
        raise RuntimeError(f"excepción Modbus {cuerpo[1]}")
    return cuerpo


def main():
    with socket.create_connection(PLC, timeout=3) as s:
        if len(sys.argv) > 1:
            valor = int(sys.argv[1])
            pedir(s, 1, struct.pack(">BHH", 6, 4, valor))
            print(f"registro 4 <- {valor} (función 6)")
            return
        tid = 0
        while True:
            tid = (tid + 1) % 65536
            r = struct.unpack(">6H", pedir(s, tid, struct.pack(">BHH", 3, 0, 6))[2:])
            print(f"{time.strftime('%H:%M:%S')}  presion(0)={r[0]:4d} ({r[0] * 10 / 1023:4.1f} bar)  "
                  f"marcha(1)={r[1]}  orden(4)={r[4]}  alarma(5)={r[5]}")
            time.sleep(1)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except (OSError, RuntimeError) as e:
        sys.exit(f"Sin respuesta de {PLC[0]}: {e}")
