/*
 * SMTP client implementation based on the original HTTP library.
 * Modified to support SMTP communication over W5500.
 *
 * Original implementation: HTTP client library.
 * Modifications: SMTP protocol handling, authentication and MIME message support.
 */

#ifndef _SMTP_H_
#define _SMTP_H_
#include "stm32f10x.h"

#define DATA_BUF_SIZE   2048

#define waitfor220 0
#define waitforHELO250 1
#define waitforAUTH334 2
#define waitforuser334 3
#define waitforpassword235 4
#define waitforsend250 5
#define waitforrcpt250 6
#define waitfordate354 7
#define waitformime250 8
#define waitforquit221 9
#define smtpidle 10

void send_mail(void);
uint8_t set_userpass(uint8_t* user, uint8_t* pass);
void MakeMIME(u8 * sender, u8 * recipient, u8 * subject, u8 * content);
int32_t smtp_routine(uint8_t sn, uint8_t* destip, uint16_t destport);
#endif /* _SMTP_H_ */
