#!/usr/bin/env python3
"""Envia los sprites empaquetados a la SD de la placa por USB.

  python3 tools/send_sd.py                  # envia tools/sdcard/mons/*.bin
  python3 tools/send_sd.py --port /dev/cu.usbmodem101
  python3 tools/send_sd.py --ls             # lista lo que hay en la SD
  python3 tools/send_sd.py --letters tools/sdcard/letters.txt   # solo las cartas
  python3 tools/send_sd.py --goals tools/sdcard/goals.txt       # solo los objetivos
"""
import argparse
import glob
import os
import sys
import time
import serial

def find_port():
    ports = glob.glob('/dev/cu.usbmodem*')
    if not ports:
        sys.exit("no encuentro la placa (/dev/cu.usbmodem*)")
    return ports[0]

def wait_line(ser, expect, timeout=10):
    end = time.time() + timeout
    while time.time() < end:
        line = ser.readline().decode(errors='replace').strip()
        if not line:
            continue
        print(f"  placa: {line}")
        if line == expect:
            return True
        if line == 'ERR':
            return False
    return False

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port')
    ap.add_argument('--ls', action='store_true')
    ap.add_argument('--letters', help='envia solo este fichero de cartas (mons/letters.txt)')
    ap.add_argument('--goals', help='envia solo este fichero de objetivos (mons/goals.txt)')
    args = ap.parse_args()

    port = args.port or find_port()
    print(f"puerto {port}")
    ser = serial.Serial(port, 115200, timeout=1)
    time.sleep(1.5)
    ser.reset_input_buffer()

    if args.ls:
        ser.write(b'LS\n')
        wait_line(ser, 'DONE', 5)
        return

    if args.letters or args.goals:
        files = []
        if args.letters:
            files.append((args.letters, 'mons/letters.txt'))
        if args.goals:
            files.append((args.goals, 'mons/goals.txt'))
    else:
        files = sorted(glob.glob(os.path.join(os.path.dirname(__file__), 'sdcard', 'mons', '*.bin')))
        if not files:
            sys.exit("no hay .bin; ejecuta antes tools/pack_pmd.py")
        files = [(p, f"mons/{os.path.basename(p)}") for p in files]
        letters = os.path.join(os.path.dirname(__file__), 'sdcard', 'letters.txt')
        if os.path.exists(letters):
            files.append((letters, 'mons/letters.txt'))
        goals = os.path.join(os.path.dirname(__file__), 'sdcard', 'goals.txt')
        if os.path.exists(goals):
            files.append((goals, 'mons/goals.txt'))

    for path, name in files:
        size = os.path.getsize(path)
        print(f"-> {name} ({size/1024:.0f} KB)")
        ser.write(f"PUT {name} {size}\n".encode())
        if not wait_line(ser, 'OK', 5):
            print("   la placa no acepto el PUT, sigo con el siguiente")
            continue
        t0 = time.time()
        ok = True
        with open(path, 'rb') as f:
            while chunk := f.read(2048):
                ser.write(chunk)
                # espera el ack '#' del bloque
                ack = ''
                while ack not in ('#', 'ERR'):
                    ack = ser.readline().decode(errors='replace').strip()
                    if ack == '':
                        ok = False
                        break
                if not ok or ack == 'ERR':
                    ok = False
                    break
        if ok and wait_line(ser, 'DONE', 30):
            kbs = size / 1024 / max(0.01, time.time() - t0)
            print(f"   ok ({kbs:.0f} KB/s)")
        else:
            print("   fallo la transferencia")
    print("listo")

if __name__ == '__main__':
    main()
