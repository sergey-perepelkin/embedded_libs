#include "stm32f10x.h"
#include "gsm.h"
#include "gps.h"

uint8_t GSM_InitConnection(Module_private* Device) {
    uint8_t attempts = 0;
    uint8_t registered = 0;

    sendUartCommandNoCheck(Device, "AT\r");
     while (!(registered = Hand(Device, "+CREG: 1,1") ||
                           Hand(Device, "+CREG: 1,5")) && attempts < 10) {
        sendUartCommandNoCheck(Device, "AT+CREG=1\r");
        sendUartCommandNoCheck(Device, "AT+CREG?\r");
        attempts++;
    }
    return registered ? 0 : 1;
}

uint8_t GSM_COMMON(Module_private* Device) {
    return sendUartCommand(Device, "AT+CGATT?\r", "OK", 1, 100);
}

uint8_t GSM_openSession(Module_private* Device) {
    GSM_termSession(Device);
     if (sendUartCommand(Device, "AT+HTTPINIT\r", "OK", 2, 100) ||
        sendUartCommand(Device, "AT+HTTPPARA=\"CID\",1\r", "OK", 2, 100)) {
        return 1;
    }
    return 0;
}

uint8_t GSM_sendGPSDataInSession(Module_private* Device) {
    GPS_Init(Device);
    sendUartCommandNoCheck(Device, "AT\r");
    if (GSM_openSession(Device))
        return 1;
    GPS_getData(Device);
    return sendUartCommand(Device,"AT+HTTPACTION=0\r","HTTPACTION:0,200",2,1000);
}

uint8_t GSM_termSession(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    return sendUartCommand(Device, "AT+HTTPTERM\r","OK",2,100);
}

uint8_t GSM_HTTPsession(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");

    if (GSMsetupInternet(Device))
        return 1;

    if (GSM_openSession(Device))
        return 1;

    GPS_getData(Device);

    return sendUartCommand(Device, "AT+HTTPACTION=0\r",
                           "HTTPACTION:0,200", 2, 1000);
}

void GSM_TerminateCREG(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommandNoCheck(Device,"AT+CREG=0\r\n");
}
void GSM_TerminateSAPBR(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommandNoCheck(Device,"AT+SAPBR=0,1\r\n");
}
void GSM_Sleepmode(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommandNoCheck(Device,"AT+CSCLK=0\r\n");
}
void GSM_TerminateCGATT(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommandNoCheck(Device,"AT+CGATT=0\r\n");
}

uint8_t GSM_Process(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    SIM908_onOffTest(Device);
    if (sendUartCommand(Device, "AT+CGATT?\r\n", "+CGATT: 1", 2, 300)) {
        if (sendUartCommand(Device, "AT+CGATT=1\r\n", "OK", 2, 300))
            return 1;
    }
    // Check GSM network registration
    if (sendUartCommand(Device, "AT+CREG?\r\n", "1,1", 2, 300)) {
        if (sendUartCommand(Device, "AT+CREG?\r\n", "1,5", 2, 300))
            return 1;
    }
    // Check GPRS bearer
    if (sendUartCommand(Device, "AT+SAPBR=2,1\r\n", "1,1", 2, 300)) {
        if (GSMsetupInternet(Device))
            return 1;
    }
    return 0;
}

uint8_t GSMsetupInternet(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    if (!sendUartCommand(Device,"AT+SAPBR=2,1\r","1,1",2,100)) // is connections established?
        return 0;
     if (sendUartCommand(Device,"AT+CGATT=1\r", "OK",1,100))
        return 1;
    if (sendUartCommand(Device,"AT+CGATT?\r", ": 1",5,100))
        return 1;
    if (sendUartCommand(Device,"AT+SAPBR=3,1,\"CONTYPE\",\"GPRS\"\r","OK",10,100) ||
    sendUartCommand(Device,"AT+SAPBR=3,1,\"APN\",\"" GSM_APN "\"\r","OK",10,100) ||
    sendUartCommand(Device,"AT+SAPBR=3,1,\"USER\",\"" GSM_USER "\"\r",10,100) ||
    sendUartCommand(Device,"AT+SAPBR=3,1,\"PWD\",\"" GSM_PASS "\"\r",10,100))
        return 1;

    //Open connection
    if (sendUartCommand(Device,"AT+SAPBR=1,1\r","OK",5,100))
        return 1;
    // Verify connection
    if (sendUartCommand(Device,"AT+SAPBR=2,1\r",": 1,1",10,100))
        return 1;
    return 0;
}
