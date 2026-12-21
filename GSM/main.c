#include "stm32f10x.h"
#include "gsm.h"
#include "gps.h"

void setup(void);

Module_private SIM908;
GSMcommands_main GSM;
SIM908commands_main SIM908_module;

void setup(void) {
    SIM908_module.onOffTest =    &SIM908_onOffTest;
    SIM908_module.Registration = &SIM908_registration;
    SIM908_module.getIMEI =      &SIM908_getIMEI;

    GSM.initConnection =       &GSM_InitConnection;
    GSM.COMMON =               &GSM_COMMON;
    GSM.setupInternet =        &GSMsetupInternet;
    GSM.HTTPsession =          &GSM_HTTPsession;
    GSM.sendGPSDataInSession = &GSM_sendGPSDataInSession;
    GSM.process =              &GSM_Process;

    GSM.openSession =          &GSM_openSession;
    GSM.termSession =          &GSM_termSession;

}

int main(void) {
    setup();

    GSM.process(&SIM908);
    GSM.initConnection(&SIM908);
    GSM.setupInternet(&SIM908);
    GSM.openSession(&SIM908);
    GSM.termSession(&SIM908);

    while(1);
}