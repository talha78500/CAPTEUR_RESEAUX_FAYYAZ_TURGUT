/*
 * protocole.h
 * TP2 - Protocole serie Raspberry Pi <-> STM32 (USART1, PA9 TX / PA10 RX, 115200 8N1)
 *
 *   GET_T       -> T=+12.50_C
 *   GET_P       -> P=102300Pa
 *   SET_K=1234  -> SET_K=OK
 *   GET_K       -> K=12.34000
 *   GET_A       -> A=+125.700
 *
 * Les commandes se terminent par '\r' ou '\n'. Chaque reponse se termine par "\r\n".
 */
#ifndef INC_PROTOCOLE_H_
#define INC_PROTOCOLE_H_

void Protocole_Process(void);   /* a appeler dans la boucle infinie */

#endif /* INC_PROTOCOLE_H_ */
