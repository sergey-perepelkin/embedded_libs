#ifndef UPS_H
#define UPS_H

//Driver for UPS KSTAR 30000

#include "stm32f10x.h"

//Modbus response information
typedef struct {
    uint16_t responseLen; 
    uint16_t Address; 
    uint16_t devAddr; 
} MODBUS_senddata_TypeDef;

// KSTAR REGISTERS DEFENITION
// Input Registers(Address:3XXXX)Data Content

#define input_a_phase_V 01
#define input_b_phase_V 02
#define input_c_phase_V 03

#define input_frequency 04

#define input_a_phase_current 05
#define input_b_phase_current 06
#define input_c_phase_current 07

#define input_a_phase_power_factor 8
#define input_b_phase_power_factor 9
#define input_c_phase_power_factor 10

#define output_a_phase_V 11
#define output_b_phase_V 12
#define output_c_phase_V 13

#define output_frequency 14

#define output_a_phase_current 15
#define output_b_phase_current 16
#define output_c_phase_current 17

#define output_a_phase_act_power 18
#define output_b_phase_act_power 19
#define output_c_phase_act_power 20

#define output_a_phase_load_percent 21
#define output_b_phase_load_percent 22
#define output_c_phase_load_percent 23

#define output_a_phase_load_peak_rate 24
#define output_b_phase_load_peak_rate 25
#define output_c_phase_load_peak_rate 26

#define bypass_a_phase_voltage 27
#define bypass_b_phase_voltage 28
#define bypass_c_phase_voltage 29

#define bypass_frequency 30

#define positive_battery_voltage 31
#define negative_battery_voltage 32

#define positive_battery_discharge_current 33
#define negative_battery_discharge_current 34

#define positive_battery_charge_current 35
#define negative_battery_charge_current 36

#define battery_capability 37 // %
#define battery_support 38    // minutes
#define battery_temprature 39 // Celsius
#define env_temperature 40    // Celsius
#define battery_lasting 41    // minutes

#define KVA1 62
#define KVA2 63
#define KVA4 64
#define KW1 65
#define KW2 66
#define KW3 67


// Modbus configuration

#define MOD_REQ_NUM             4
#define MOD_REQ_LENGTH          8

#define MOD_REGISTER_OFFSET     0x30

#define MOD_READY               0
#define MOD_BUSY                1

#define MOD_SLAVE_DEV_ID        0x01
#define MOD_LENGTH_FIELD        0x75
#define MOD_READ_INPUT          0x04

uint16_t ModRTU_CRC(const uint8_t *buf, uint8_t len);

void MB_RTS_set(uint8_t val);
uint8_t MB_RTS_get(void);
const uint8_t *MOD_req_get(void);

void MOD_calc_crc(uint8_t *data, uint8_t len);
void MODBUS_decode_response(void);
void send_Uart_int(USART_TypeDef *USARTx, const uint8_t *data, uint16_t len);
void Modbus_getValues(void);
uint16_t get_input_30000_bank(uint16_t reg);
void MODBUS_IRQHandler(USART_TypeDef *USARTx);

#endif
