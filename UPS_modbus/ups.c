#include "stm32f10x.h"
#include "usart.h"
#include "ups.h"

/*This library is used for fetch values from Modbus slave device

//Modbus request routine for every second
void send_task(void) {
    if (MB_RTS_get() == MOD_READY) {
        print_json(); //Create json page for fetching data from WEB
        MB_RTS_set(MOD_BUSY);
        send_Uart_int(USART1,(uint8_t*)MOD_req_get(),MOD_REQ_LENGTH);
    }
}

int main(void) {
    while(1) {
        send_task(void);
    }
}

//Simple state machine code
    int ModbusIDLE = 1000;
    ...
    OneMsInterruptHandler(void)
    if (MB_RTS_get() == MOD_BUSY) {
        ModbusIDLE--;
    if (ModbusIDLE == 0) {
        MB_RTS_set(MOD_READY);
        ModbusIDLE = 1000;
        }
    }

*/

uint8_t MOD_request[MOD_REQ_NUM][MOD_REQ_LENGTH] =
           {{MOD_SLAVE_DEV_ID, 0x04, MOD_LENGTH_FIELD, 0x30 + input_a_phase_V, 0x00, 0x0A},
            {MOD_SLAVE_DEV_ID, 0x04, MOD_LENGTH_FIELD, 0x30 + battery_capability, 0x00, 0x05},
            {MOD_SLAVE_DEV_ID, 0x04, MOD_LENGTH_FIELD, 0x30 + output_a_phase_V, 0x00, 0x10},
            {MOD_SLAVE_DEV_ID, 0x04, MOD_LENGTH_FIELD, 0x30 + KVA1, 0x00, 0x06}};

int modbus_ready_flag = 0;
 
MODBUS_senddata_TypeDef MODBUS_senddata;

uint16_t input_30000_bank[100];

int mod_req_cnt = 0;

//switch requests round-robin and return pointer
int MOD_req_get(void) {
    mod_req_cnt++;
    if (mod_req_cnt == MOD_REQ_NUM)
        mod_req_cnt = 0;
    return (int)MOD_request + mod_req_cnt * MOD_REQ_LENGTH;
}

void MOD_calc_crc(uint8_t * data, int len) {
    uint16_t crc_mb = ModRTU_CRC(data, len-2);
    data[len-2] = (uint8_t)(crc_mb & 0xFF);
    data[len-1] = (uint8_t)(crc_mb >> 8);
}

void send_Uart_int(USART_TypeDef* USARTx, uint8_t *s, uint16_t len) {
    for (int i = 0; i < len; i++) {
        while(USART_GetFlagStatus(USARTx, USART_FLAG_TXE)== RESET){}
        USART_SendData(USARTx, s[i]);
    }
    MODBUS_senddata.responseLen = s[5]*2 + 5;
    MODBUS_senddata.Address = s[3];
}

/*
Modbus Ready-To-Send controls
Usage:
modbus_ready_set(MOD_BUSY)
modbus_ready_set(MOD_READY)
*/
void MB_RTS_set(int val) { 
    modbus_ready_flag = val;
}

int MB_RTS_get(void) {
    return modbus_ready_flag;
}

//Get value from 30000 MODBUS bank buffer
uint16_t get_input_30000_bank(int reg) {
    return (uint16_t)(input_30000_bank[reg]);
}

void MODBUS_decode_response(void) {
    if(RecieverBuffer[0] == MOD_SLAVE_DEV_ID && RecieverBuffer[1] == MOD_READ_INPUT)
    {
        uint16_t crc = ModRTU_CRC(RecieverBuffer, RecieverBuffer[2]+3);
        if (crc == (RecieverBuffer[RecieverBuffer[2]+ 4]<<8) +  //CRC hi
            (RecieverBuffer[RecieverBuffer[2]+ 3])) {           //CRC lo
            int j=0;
            for (int i = 3; i < RecieverBuffer[2]/2+3; i++)
            {
                input_30000_bank[MODBUS_senddata.Address-0x33+i] =
                    RecieverBuffer[i+j+1] + (RecieverBuffer[i+j]<<8);
                j++;
            }
        }
    }
}

uint16_t ModRTU_CRC(uint8_t *buf, int len) {
    uint16_t crc = 0xFFFF;

    for (int pos = 0; pos < len; pos++) {
        crc ^= (uint16_t)buf[pos];          // XOR byte into least sig. byte of crc
  
        for (int i = 8; i != 0; i--) {    // Loop over each bit
            if ((crc & 0x0001) != 0) {      // If the LSB is set
            crc >>= 1;                    // Shift right and XOR 0xA001
            crc ^= 0xA001;
        } else                            // Else LSB is not set
        crc >>= 1;                    // Just shift right
        }
    }
    //Note, this number has low and high bytes swapped, so use it accordingly (or swap bytes)s
    return crc;
}

void MODBUS_IRQHandler(void) {
    if (USART1->SR & USART_SR_RXNE) {
        USART1->SR&=~USART_SR_RXNE; 
        RecieverBuffer[RecieverPointer] = USART1->DR;
        RecieverPointer++;
        if (RecieverPointer == MODBUS_senddata.responseLen) {
            MODBUS_decode_response();
            MODBUS_senddata.responseLen = 0;
            MODBUS_senddata.Address = 0;
            RecieverPointer = 0;
        }
    }
}