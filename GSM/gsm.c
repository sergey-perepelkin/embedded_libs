#include "stm32f10x.h"
#include "gsm.h"
#include "gps.h"

void GSM_initConnection(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
        while(!(Hand(Device,"+CREG: 1,1") || Hand(Device,"+CREG: 1,5"))) {
            sendUartCommandNoCheck(Device,"AT+CREG=1\r");
            sendUartCommandNoCheck(Device,"AT+CREG?\r");
        }
}

void GSM_COMMON(Module_private* Device) {
        sendUartCommand(Device, "AT+CGATT?\r","OK",1,100);
}

uint8_t GSM_openSession(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommand(Device, "AT+HTTPTERM\r","ERROR",1,100);    //terminate http session
    sendUartCommand(Device, "AT+HTTPINIT\r","OK",2,100);       //init http service
    sendUartCommand(Device,"AT+HTTPPARA=\"CID\",1\r","OK",2,100);
    return 1;
}

uint8_t GSM_sendGPSDataInSession(Module_private* Device) {
    GPS_Init(Device);
    sendUartCommandNoCheck(Device, "AT\r");
    if (sendUartCommand(Device, "AT+HTTPINIT\r","OK",1,100))
        GSM_openSession(Device);
    GPS_getData(Device);
    sendUartCommand(Device,"AT+HTTPACTION=0\r","HTTPACTION:0,200",2,1000); // GET
    return 1;
}

uint8_t GSM_termSession(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
        sendUartCommand(Device, "AT+HTTPTERM\r","OK",2,100);    //terminate http
    return 1;
    }

uint8_t GSM_HTTPsession(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    GSMsetupInternet(Device);
    sendUartCommand(Device, "AT+HTTPTERM\r","ERROR",1,100);
    sendUartCommand(Device, "AT+HTTPINIT\r","OK",2,100); 
    sendUartCommand(Device,"AT+HTTPPARA=\"CID\",1\r","OK",2,100);
    GPS_getData(Device);
    sendUartCommand(Device,"AT+HTTPACTION=0\r","HTTPACTION:0,200",2,1000); // GET
    return 1;
}

uint8_t GSM_TerminateCREG(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommandNoCheck(Device,"AT+CREG=0\r\n");
    return 0;
}
uint8_t GSM_TerminateSAPBR(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommandNoCheck(Device,"AT+SAPBR=0,1\r\n");
    return 0;
}
uint8_t GSM_Sleepmode(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommandNoCheck(Device,"AT+CSCLK=0\r\n");
    return 0;
}
uint8_t GSM_TerminateCGATT(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    sendUartCommandNoCheck(Device,"AT+CGATT=0\r\n");
    return 0;
}

uint8_t GSM_Process(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    SIM908_onOffTest(Device);
        if (sendUartCommand(Device,"AT+CGATT?\r\n","+CGATT: 1",2,300)) //is GPRS present?
            sendUartCommand(Device,"AT+CGATT=1\r\n","OK",2,300);
        if (sendUartCommand(Device,"AT+CREG?\r\n","1,1",2,300)) //is GSM network is available?
            sendUartCommandNoCheck(Device,"AT+CREG=1\r\n");
        if (sendUartCommand(Device,"AT+SAPBR=2,1\r\n","1,1",2,300))// is connections established?
            GSMsetupInternet(Device);
        return 1;
}
uint8_t GSMsetupInternet(Module_private* Device) {
    sendUartCommandNoCheck(Device, "AT\r");
    if (sendUartCommand(Device,"AT+SAPBR=2,1\r","1,1",2,100)==1) // is connections established?
        return 0;
    sendUartCommand(Device,"AT+CGATT=1\r", "OK",1,100);
    if (!sendUartCommand(Device,"AT+CGATT?\r", ": 1",5,100))
        return 0;
    sendUartCommand(Device,"AT+SAPBR=3,1,\"CONTYPE\",\"GPRS\"\r","OK",10,100);
    sendUartCommand(Device,"AT+SAPBR=3,1,\"APN\",\"internet.mts.ru\"\r","OK",10,100);
    sendUartCommand(Device,"AT+SAPBR=3,1,\"USER\",\"mts\"\r","OK",10,100);
    sendUartCommand(Device,"AT+SAPBR=3,1,\"PWD\",\"mts\"\r","OK",10,100);
    if (sendUartCommand(Device,"AT+SAPBR=2,1\r","1,1",2,100)==1) { //if connection established?
        sendUartCommandNoCheck(Device, "AT\r");
        return 0;
    } else {
        sendUartCommand(Device,"AT+SAPBR=1,1\r","OK",5,100);
        sendUartCommand(Device,"AT+SAPBR=2,1\r",": 1,1",10,100);
    }
    return 1;
}