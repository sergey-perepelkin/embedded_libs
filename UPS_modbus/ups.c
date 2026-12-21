#include "stm32f10x.h"
#include "usart.h"
#include "ups.h"

static const uint8_t MOD_request[MOD_REQ_NUM][MOD_REQ_LENGTH] = {
    {MOD_SLAVE_DEV_ID, MOD_READ_INPUT, MOD_LENGTH_FIELD,
     MOD_REGISTER_OFFSET + input_a_phase_V, 0x00, 0x0A, 0x00, 0x00},

    {MOD_SLAVE_DEV_ID, MOD_READ_INPUT, MOD_LENGTH_FIELD,
     MOD_REGISTER_OFFSET + battery_capability, 0x00, 0x05, 0x00, 0x00},

    {MOD_SLAVE_DEV_ID, MOD_READ_INPUT, MOD_LENGTH_FIELD,
     MOD_REGISTER_OFFSET + output_a_phase_V, 0x00, 0x10, 0x00, 0x00},

    {MOD_SLAVE_DEV_ID, MOD_READ_INPUT, MOD_LENGTH_FIELD,
     MOD_REGISTER_OFFSET + KVA1, 0x00, 0x06, 0x00, 0x00}
};

#define MODBUS_BUFFER_SIZE 256
#define MODBUS_REGISTER_COUNT 100

static uint8_t RecieverBuffer[MODBUS_BUFFER_SIZE];
static volatile uint16_t RecieverPointer = 0;
volatile uint8_t modbus_ready_flag = MOD_READY;
 
MODBUS_senddata_TypeDef MODBUS_senddata;

uint16_t input_30000_bank[MODBUS_REGISTER_COUNT];

static uint8_t mod_req_cnt = 0;

//switch requests round-robin and return pointer
const uint8_t *MOD_req_get(void)
{
    const uint8_t *request = MOD_request[mod_req_cnt];
    mod_req_cnt++;
    if (mod_req_cnt >= MOD_REQ_NUM) {
        mod_req_cnt = 0;
    }
    return request;
}

void MOD_calc_crc(uint8_t * data, uint8_t len) {
    if (data == NULL || len < 2) {
        return;
    }
    uint16_t crc_mb = ModRTU_CRC(data, len-2);
    data[len-2] = (uint8_t)(crc_mb & 0xFF);
    data[len-1] = (uint8_t)(crc_mb >> 8);
}

void send_Uart_int(USART_TypeDef* USARTx, const uint8_t *data, uint16_t len) {
    if (USARTx == NULL || data == NULL || len != MOD_REQ_LENGTH) {
        return;
    }
    uint8_t tx_buffer[MOD_REQ_LENGTH];

    for (uint16_t i = 0; i < len; i++) {
        tx_buffer[i] = data[i];
    }

    MOD_calc_crc(tx_buffer, len);
    uint16_t register_count =
        ((uint16_t)tx_buffer[4] << 8) | tx_buffer[5];

    MODBUS_senddata.responseLen = register_count * 2 + 5;
    MODBUS_senddata.Address = tx_buffer[3];
    MODBUS_senddata.devAddr = tx_buffer[0];

    for (uint16_t i = 0; i < len; i++) {
        while(USART_GetFlagStatus(USARTx, USART_FLAG_TXE)== RESET);
        USART_SendData(USARTx, tx_buffer[i]);
    }
}

/*
Modbus Ready-To-Send controls
Usage:
modbus_ready_set(MOD_BUSY)
modbus_ready_set(MOD_READY)
*/
void MB_RTS_set(uint8_t val) {
    modbus_ready_flag = val;
}

uint8_t MB_RTS_get(void) {
    return modbus_ready_flag;
}

// Get value from input register bank
uint16_t get_input_30000_bank(uint16_t reg) {
    if (reg < 0 || reg >= MODBUS_REGISTER_COUNT) {
        return 0;
    }
    return input_30000_bank[reg];
}

void MODBUS_decode_response(void) {
    uint16_t byte_count = RecieverBuffer[2];

    if(RecieverBuffer[0] != MOD_SLAVE_DEV_ID ||
        RecieverBuffer[1] != MOD_READ_INPUT) {
        return;
    }
    uint16_t crc = ModRTU_CRC(RecieverBuffer, byte_count + 3);
    uint16_t received_crc = (RecieverBuffer[byte_count + 4] << 8) +
                            (RecieverBuffer[byte_count + 3]);
    if (crc != received_crc) {
        return;
    }

     uint16_t register_count = byte_count / 2;

    for (int i = 0; i < register_count; i++) {
        input_30000_bank[MODBUS_senddata.Address - MOD_REGISTER_OFFSET + i] =
            (RecieverBuffer[3 + i * 2] << 8) |
            RecieverBuffer[4 + i * 2];
    }
}


    uint16_t ModRTU_CRC(const uint8_t *buf, uint8_t len) {
    uint16_t crc = 0xFFFF;

    for (int pos = 0; pos < len; pos++) {
        crc ^= (uint16_t)buf[pos];          // XOR byte into least sig. byte of crc
  
        for (uint8_t i = 8; i != 0; i--) {    // Loop over each bit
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

void MODBUS_IRQHandler(USART_TypeDef *USARTx) {
    if (USARTx->SR & USART_SR_RXNE) {
         uint8_t received_byte = (uint8_t)USARTx->DR;

        if (RecieverPointer < MODBUS_BUFFER_SIZE) {
            RecieverBuffer[RecieverPointer++] = received_byte;
        } else {
            RecieverPointer = 0;
            MODBUS_senddata.responseLen = 0;
            return;
        }
        if ((MODBUS_senddata.responseLen > 0) && (RecieverPointer == MODBUS_senddata.responseLen)) {
            MODBUS_decode_response();
            MODBUS_senddata.responseLen = 0;
            MODBUS_senddata.Address = 0;
            RecieverPointer = 0;
        }
    }
}