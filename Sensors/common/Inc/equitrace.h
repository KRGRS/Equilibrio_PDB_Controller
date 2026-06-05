/*
 * equitrace.h
 *
 *  Created on: 18.05.2026
 *      Author: pasci
 */

#ifndef EQUILIBRIO_PDB_CONTROLLER_SENSORS_COMMON_INC_EQUITRACE_H_
#define EQUILIBRIO_PDB_CONTROLLER_SENSORS_COMMON_INC_EQUITRACE_H_

#include <stdint.h>
#include <stddef.h>

#define EQUITRACE_MAGIC_0 0xE0
#define EQUITRACE_MAGIC_1 0xE0
#define EQUITRACE_VERSION 0x01

#define EQUITRACE_HEADER_LENGTH 7U
#define EQUITRACE_CRC_LENGTH 2U

#define EQUITRACE_MAX_FRAME_LENGTH 128U
#define MAX_PAYLOAD_LENGTH (EQUITRACE_MAX_FRAME_LENGTH - EQUITRACE_HEADER_LENGTH - EQUITRACE_CRC_LENGTH)

#define MAX_MESSAGE_LENGTH 64U

// defines for the STREAM BUFFER parser
#define EQUITRACE_RX_BUFFER_SIZE 256U

typedef struct __attribute__((packed)) {
	uint8_t magic0;
	uint8_t magic1;
	uint8_t version;
	uint8_t type;
	uint8_t id;
	uint8_t seq;
	uint8_t len;
} equitrace_header_t;

typedef struct __attribute__((packed)){
	int32_t bus_mV;
	int32_t current_mA;
	int32_t power_mW;
} equitrace_ina_payload_t;

typedef struct __attribute__((packed)){
	int32_t temperature;
} equitrace_temp_payload_t;

typedef struct __attribute__((packed)){
	uint8_t flag_to_set;
} equitrace_command_payload_t;

typedef struct __attribute__((packed)){
	uint8_t flags;
	uint32_t counter;
	uint32_t timestamp_ms;
} equitrace_lora_payload_t;

typedef enum {
	// standart types
	EQUITRACE_ERROR = 0x00,
	EQUITRACE_TASK_UPDATE = 0x01,

	// measurements
	EQUITRACE_INA_MEAS = 0x0A,
	EQUITRACE_TEMP_MEAS = 0x0B,

	// after 0x0F everything should have to do with reception;
	EQUITRACE_CONFIG_SENS = 0x12,
	EQUITRACE_CHANGE_POWER = 0x1A,

	// LORA_Things
	EQUITRACE_HEARTBEAT = 0x2A,

	// some last special cases
	EQUITRACE_HUMAN_READABLE = 0xEF,
	EQUITRACE_E_STOP = 0xFF
	,
	// Tonbandgeraet snapshot chunk
	EQUITRACE_TBAND_CHUNK = 0x40,
} equitrace_type_t;

typedef enum {
    EQUITRACE_PARSE_OK = 0,
    EQUITRACE_PARSE_NULL,
    EQUITRACE_PARSE_TOO_SHORT,
    EQUITRACE_PARSE_BAD_MAGIC,
    EQUITRACE_PARSE_BAD_VERSION,
    EQUITRACE_PARSE_BAD_TYPE,
    EQUITRACE_PARSE_BAD_PAYLOAD_LEN,
    EQUITRACE_PARSE_BAD_FRAME_LEN,
    EQUITRACE_PARSE_BAD_CRC,
} equitrace_parse_result_t;



uint8_t equitrace_pack(uint8_t *out, uint8_t type, uint8_t id, uint8_t seq, const uint8_t *payload, uint8_t payload_len);

uint8_t equitrace_unpack_command(const uint8_t *frame, uint16_t frame_len, equitrace_command_payload_t *cmd);

uint8_t equitrace_unpack_lora_frame(const uint8_t *frame, uint16_t frame_len, uint8_t *type_out, equitrace_lora_payload_t *cmd);

uint8_t equitrace_try_parse_command_from_stream(uint8_t byte, equitrace_command_payload_t *cmd);


#endif /* EQUILIBRIO_PDB_CONTROLLER_SENSORS_COMMON_INC_EQUITRACE_H_ */
