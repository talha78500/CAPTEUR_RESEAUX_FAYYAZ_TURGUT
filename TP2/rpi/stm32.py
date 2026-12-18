#!/usr/bin/env python3
"""
TP2 - Commande du STM32 depuis le Raspberry Pi (section 3.3)

Liaison : /dev/ttyAMA0 (GPIO14 TX / GPIO15 RX), 115200 8N1
Protocole :
    GET_T       -> T=+12.50_C
    GET_P       -> P=102300Pa
    SET_K=1234  -> SET_K=OK
    GET_K       -> K=12.34000
    GET_A       -> A=+125.700

Utilisation :
    python3 stm32.py            # interroge toutes les valeurs une fois
    python3 stm32.py --boucle   # affiche les valeurs toutes les secondes
"""
import sys
import time

import serial

PORT = "/dev/ttyAMA0"
BAUDRATE = 115200


class STM32:
    def __init__(self, port=PORT, baudrate=BAUDRATE, timeout=1.0):
        self.ser = serial.Serial(port, baudrate, timeout=timeout)
        time.sleep(0.1)
        self.ser.reset_input_buffer()

    def close(self):
        self.ser.close()

    def commande(self, cmd):
        """Envoie une commande et renvoie la ligne de reponse (sans \\r\\n)."""
        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode("ascii"))
        rep = self.ser.readline().decode("ascii", errors="replace").strip()
        if not rep:
            raise TimeoutError(f"Pas de reponse du STM32 a '{cmd}' (cablage RX/TX ? GND commun ?)")
        return rep

    # --- une fonction par ordre du protocole ---

    def get_T(self):
        """Temperature compensee en degC (ex : 'T=+12.50_C' -> 12.5)."""
        rep = self.commande("GET_T")
        return float(rep[2:].replace("_C", ""))

    def get_P(self):
        """Pression compensee en Pa (ex : 'P=102300Pa' -> 102300)."""
        rep = self.commande("GET_P")
        return int(rep[2:].replace("Pa", ""))

    def set_K(self, k):
        """Fixe le coefficient K. k est un reel (ex : 12.34 -> envoie SET_K=1234)."""
        rep = self.commande(f"SET_K={round(k * 100)}")
        return rep == "SET_K=OK"

    def get_K(self):
        """Coefficient K (ex : 'K=12.34000' -> 12.34)."""
        rep = self.commande("GET_K")
        return float(rep[2:])

    def get_A(self):
        """Angle en degres (ex : 'A=+125.700' -> 125.7)."""
        rep = self.commande("GET_A")
        return float(rep[2:])


def main():
    stm = STM32()
    try:
        print("SET_K(12.34) :", "OK" if stm.set_K(12.34) else "ERREUR")
        print("K =", stm.get_K())
        while True:
            print(f"T = {stm.get_T():6.2f} C   P = {stm.get_P():6d} Pa   A = {stm.get_A():8.3f} deg")
            if "--boucle" not in sys.argv:
                break
            time.sleep(1)
    except KeyboardInterrupt:
        pass
    finally:
        stm.close()


if __name__ == "__main__":
    main()
