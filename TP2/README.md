# TP2 – Interfaçage STM32 ↔ Raspberry Pi Zero

## Contenu
- `TP2_STM32/` : projet STM32CubeIDE (Nucleo F446RE), copié depuis TP1 puis adapté.
  - `Core/Src/capteurs.c` : BMP280 (T, P compensées en entier 32 bits) + MPU9250 (angle).
  - `Core/Src/protocole.c` : protocole série sur **USART1** (PA9 TX / PA10 RX, 115200 8N1).
  - UART2 (USB) : traces de débogage (`printf`).
- `rpi/stm32.py` : script Python3 (pyserial) sur le Raspberry, une fonction par commande.

## Protocole
| Requête RPi | Réponse STM32 | Détail |
|---|---|---|
| `GET_T` | `T=+12.50_C` | température compensée |
| `GET_P` | `P=102300Pa` | pression compensée |
| `SET_K=1234` | `SET_K=OK` | K en 1/100 |
| `GET_K` | `K=12.34000` | |
| `GET_A` | `A=+125.700` | inclinaison (accéléromètre MPU9250), en degrés |

Les commandes finissent par `\r` ou `\n`, les réponses par `\r\n`. Commande inconnue → `ERR_CMD`.

## Câblage STM32 ↔ Raspberry (3,3 V des deux côtés)
| Nucleo | Raspberry Pi Zero |
|---|---|
| PA9 (USART1_TX, D8) | GPIO15 RXD (broche 10) |
| PA10 (USART1_RX, D2) | GPIO14 TXD (broche 8) |
| GND | GND (broche 6) |

## Configuration du Raspberry (3.1)
- Image Raspberry Pi OS Lite 32 bits via Rpi Imager : hostname `rpi-ti`, utilisateur `talha78500`, SSH activé.
- `config.txt` (après `[all]`) : `enable_uart=1`, `dtoverlay=disable-bt` → UART PL011 sur `/dev/ttyAMA0`.
- `cmdline.txt` : `console=serial0,115200` retiré → le noyau libère le port série.
- Connexion : `ssh talha78500@rpi-ti.local`. Adresse IP obtenue par **DHCP** auprès du routeur.
- minicom : le miroir apt par défaut renvoyait 403 → paquet récupéré sur `archive.raspbian.org` et installé avec `sudo dpkg -i`.

## Tests
1. Loopback : relier GPIO14 et GPIO15, `minicom -D /dev/ttyAMA0` (CTRL+A O : flux matériel OFF), les caractères tapés s'affichent.
2. Protocole à la main : STM32 branché, `minicom -D /dev/ttyAMA0 -b 115200`, activer l'écho local (CTRL+A E), taper `GET_T` + Entrée.
3. Python : `sudo apt install python3-serial` (ou `pip3 install pyserial`), puis `python3 stm32.py --boucle`.
