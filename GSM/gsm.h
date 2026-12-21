#ifndef GSM_H
#define GSM_H
#include "sim908.h"

typedef struct {
    uint8_t (*setupInternet)(Module_private*);
    void (*InitConnection)(Module_private*);
    void (*IMEI)(Module_private*);
    void (*COMMON)(Module_private*);
    uint8_t (*HTTPsession)(Module_private*);
    uint8_t (*openSession)(Module_private*);
    uint8_t (*sendGPSDataInSession)(Module_private*);
    uint8_t (*termSession)(Module_private*);
    uint8_t (*process)(Module_private*);
} GSMcommands_main;

void GSM_InitConnection(Module_private* Device);
void GSM_COMMON(Module_private* Device);
uint8_t GSM_HTTPsession(Module_private* Device);
uint8_t GSMsetupInternet(Module_private* Device);

uint8_t GSM_openSession(Module_private* Device);
uint8_t GSM_sendGPSDataInSession(Module_private* Device);
uint8_t GSM_termSession(Module_private* Device);
uint8_t GSM_Process(Module_private* Device);

uint8_t GSM_TerminateCREG(Module_private* Device); //test functions
uint8_t GSM_TerminateSAPBR(Module_private* Device);
uint8_t GSM_TerminateCGATT(Module_private* Device);
uint8_t GSM_Sleepmode(Module_private* Device);

#endif //GSM_H
