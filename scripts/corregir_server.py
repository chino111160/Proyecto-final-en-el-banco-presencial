"""Corrige el server.py que genera el Explorador OPC UA del ot-lab para variables por «pasarela Modbus».

Autor: Efraín Adolfo Alvarado Plasencia.

El generador (opcua-explorer/generator.py) tiene dos fallos que hacen caer a opcua-py:
  1. Con tipos enteros (como UInt16) envuelve dos veces el valor leído y muere al arrancar
     con «TypeError: type Variant doesn't define __round__ method».
  2. Si el equipo Modbus no responde, pymodbus lanza una excepción que nadie atrapa y el
     servidor muere, aunque el propio generador dice que en ese caso debe devolver None.

Se aplica DESPUÉS de cada «Guardar y reiniciar opcua-py», porque el editor reescribe el archivo:

    python3 corregir_server.py ~/ot-lab/opcua/server.py
    docker restart opcua-py
"""
import re
import sys

DOBLE = re.compile(r"_v = ua\.Variant\(round\((leer_modbus\(.*\))\), ua\.VariantType\.\w+\)")
INICIO = "    c = _modbus.get((host, puerto))\n"
LECTURA = "    r = getattr(c, funcion)(direccion, count=1, device_id=unit)\n"
CORTE = """    if time.monotonic() < _caido.get((host, puerto), 0):
        return None   # no respondió hace poco: no bloquear el servidor reintentando
"""
PROTEGIDA = """    try:
        r = getattr(c, funcion)(direccion, count=1, device_id=unit)
    except Exception:
        c.close()
        _caido[(host, puerto)] = time.monotonic() + 5
        return None
"""


def main():
    ruta = sys.argv[1]
    with open(ruta, encoding="utf-8") as f:
        codigo = f.read()

    codigo, dobles = DOBLE.subn(r"_v = \1", codigo)

    protegidas = 0
    if LECTURA in codigo and INICIO in codigo and "_caido" not in codigo:
        codigo = codigo.replace(LECTURA, PROTEGIDA).replace(INICIO, CORTE + INICIO)
        codigo = codigo.replace("_modbus = {}\n", "_modbus = {}\n_caido = {}\n", 1).replace("import asyncio\n", "import asyncio\nimport time\n", 1)
        protegidas = 1

    compile(codigo, ruta, "exec")
    with open(ruta, "w", encoding="utf-8", newline="\n") as f:
        f.write(codigo)
    print(f"{ruta}: {dobles} lecturas con doble envoltura corregidas, protección ante PLC mudo: "
          f"{'añadida' if protegidas else 'ya estaba o no aplica'}")


if __name__ == "__main__":
    main()
