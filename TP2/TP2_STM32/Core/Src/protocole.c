/*
 * protocole.c
 * TP2 - Protocole serie Raspberry Pi <-> STM32 (voir protocole.h)
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "main.h"
#include "capteurs.h"
#include "protocole.h"

extern UART_HandleTypeDef huart1;   /* liaison Raspberry Pi */

#define CMD_MAX 32

static char     cmd[CMD_MAX];
static uint8_t  cmd_len = 0;
static int32_t  K = 0;              /* coefficient K en 1/100 */

static void Send(const char *s)
{
	HAL_UART_Transmit(&huart1, (uint8_t *)s, strlen(s), HAL_MAX_DELAY);
	HAL_UART_Transmit(&huart1, (uint8_t *)"\r\n", 2, HAL_MAX_DELAY);
	printf("  -> %s\r\n", s);       /* trace sur l'UART2 (PC) */
}

static void Execute(const char *c)
{
	char rep[24];

	printf("RPi : %s\r\n", c);

	if (strcmp(c, "GET_T") == 0) {
		int32_t T = BMP280_Get_Temperature();          /* 1/100 degC */
		int32_t a = labs(T);
		snprintf(rep, sizeof rep, "T=%c%02ld.%02ld_C", T < 0 ? '-' : '+', a / 100, a % 100);
	}
	else if (strcmp(c, "GET_P") == 0) {
		uint32_t P = BMP280_Get_Pressure();            /* Pa */
		snprintf(rep, sizeof rep, "P=%06luPa", P);
	}
	else if (strncmp(c, "SET_K=", 6) == 0) {
		char *end;
		long v = strtol(c + 6, &end, 10);
		if (end != c + 6 && *end == '\0') {
			K = v;
			snprintf(rep, sizeof rep, "SET_K=OK");
		} else {
			snprintf(rep, sizeof rep, "SET_K=ERR");
		}
	}
	else if (strcmp(c, "GET_K") == 0) {
		int32_t a = labs(K);
		snprintf(rep, sizeof rep, "K=%s%02ld.%02ld000", K < 0 ? "-" : "", a / 100, a % 100);
	}
	else if (strcmp(c, "GET_A") == 0) {
		int32_t A = MPU9250_Get_Angle();               /* millidegres */
		int32_t a = labs(A);
		snprintf(rep, sizeof rep, "A=%c%03ld.%03ld", A < 0 ? '-' : '+', a / 1000, a % 1000);
	}
	else {
		snprintf(rep, sizeof rep, "ERR_CMD");
	}

	Send(rep);
}

/* Lecture caractere par caractere (scrutation) : on accumule jusqu'a '\r' ou '\n'. */
void Protocole_Process(void)
{
	uint8_t ch;

	if (HAL_UART_Receive(&huart1, &ch, 1, 10) != HAL_OK)
		return;

	if (ch == '\r' || ch == '\n') {
		if (cmd_len > 0) {
			cmd[cmd_len] = '\0';
			Execute(cmd);
			cmd_len = 0;
		}
	}
	else if (cmd_len < CMD_MAX - 1) {
		cmd[cmd_len++] = (char)ch;
	}
	else {
		cmd_len = 0;                /* commande trop longue : on jette */
	}
}
