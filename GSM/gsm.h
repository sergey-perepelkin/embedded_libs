#ifndef GSM_H
#define GSM_H

#include "sim908.h"

#define GSM_APN  "internet.provider.ru"
#define GSM_USER "provider"
#define GSM_PASS "provider"

typedef struct {
    uint8_t (*setupInternet)(Module_private*);
    uint8_t (*InitConnection)(Module_private*);
    void (*IMEI)(Module_private*);
    uint8_t (*Common)(Module_private*);
    uint8_t (*HTTPsession)(Module_private*);
    uint8_t (*openSession)(Module_private*);
    uint8_t (*sendGPSDataInSession)(Module_private*);
    uint8_t (*termSession)(Module_private*);
    uint8_t (*process)(Module_private*);
} GSMcommands_main;

uint8_t GSM_InitConnection(Module_private* Device);
uint8_t GSM_Common(Module_private* Device);
uint8_t GSM_HTTPsession(Module_private* Device);
uint8_t GSMsetupInternet(Module_private* Device);

uint8_t GSM_openSession(Module_private* Device);
uint8_t GSM_sendGPSDataInSession(Module_private* Device);
uint8_t GSM_termSession(Module_private* Device);
uint8_t GSM_Process(Module_private* Device);

void GSM_TerminateCREG(Module_private* Device);
void GSM_TerminateSAPBR(Module_private* Device);
void GSM_TerminateCGATT(Module_private* Device);
void GSM_Sleepmode(Module_private* Device);

#endif // GSM_H
