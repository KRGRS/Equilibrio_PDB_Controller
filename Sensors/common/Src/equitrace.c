/*
 * equitrace.c
 *
 *  Created on: 18.05.2026
 *      Author: pasci
 */
#include "equitrace.h"
#include <string.h>

static uint16_t crc16_ccitt(const uint8_t *data, uint16_t len)
{
	uint16_t crc = 0xFFFF;

	for (uint16_t i = 0; i < len; i++) {
		crc ^= ((uint16_t)data[i] << 8);

		for (uint8_t bit = 0; bit < 8; bit++) {
			if (crc & 0x8000U) {
				crc = (uint16_t)((crc << 1) ^ 0x1021U);
			} else {
				crc = (uint16_t)(crc << 1);
			}
		}
	}

	return crc;
}

uint8_t equitrace_pack(uint8_t *out, uint8_t type, uint8_t id, uint8_t seq, const uint8_t *payload, uint8_t payload_len){

	if(out == NULL){
		return 0;
	}

	if (payload_len > MAX_PAYLOAD_LENGTH){
		return 0;
	}

	if (payload_len > 0 && payload == NULL){
		return 0;
	}

	uint16_t idx = 0;

	out[idx++] = EQUITRACE_MAGIC_0;
	out[idx++] = EQUITRACE_MAGIC_1;
	out[idx++] = EQUITRACE_VERSION;
	out[idx++] = type;
	out[idx++] = id;
	out[idx++] = seq;
	out[idx++] = payload_len;

	if(payload_len > 0){
		memcpy(&out[idx], payload, payload_len);
		idx += payload_len;
	}

	uint16_t crc = crc16_ccitt(out, idx);

	out[idx++] = (uint8_t)(crc & 0xFF);
	out[idx++] = (uint8_t)((crc >> 8) & 0xFF);

	return idx;
}

uint8_t equitrace_unpack_command(const uint8_t *frame, uint16_t frame_len, equitrace_command_payload_t *cmd){

	if(frame == NULL || cmd == NULL){
		return 1;
	}

	if(frame_len < EQUITRACE_HEADER_LENGTH + EQUITRACE_CRC_LENGTH){
		return 1;
	}

	if(frame[0] != EQUITRACE_MAGIC_0 || frame[1] != EQUITRACE_MAGIC_1){
		return 1;
	}

	if(frame[2] != EQUITRACE_VERSION){
		return 1;
	}

	uint8_t type = frame[3];
	uint8_t payload_len = frame[6];

	if(type != EQUITRACE_CHANGE_POWER){
		return 1;
	}

	if (payload_len != sizeof(equitrace_command_payload_t)) {
		return 1;
	}

	uint16_t expected_len = EQUITRACE_HEADER_LENGTH + payload_len + EQUITRACE_CRC_LENGTH;

	if (frame_len != expected_len) {
		return 1;
	}

	uint16_t crc_rx = (uint16_t)frame[frame_len - 2]
									  | ((uint16_t)frame[frame_len - 1] << 8);

	uint16_t crc_calc = crc16_ccitt(frame, frame_len - 2);

	if (crc_rx != crc_calc) {
		return 1;
	}

	memcpy(cmd, &frame[EQUITRACE_HEADER_LENGTH], sizeof(equitrace_command_payload_t));

	return 0;
}

uint8_t equitrace_unpack_lora_frame(const uint8_t *frame,
		uint16_t frame_len,
		uint8_t *type_out,
		equitrace_lora_payload_t *cmd)
{
	if (frame == NULL || cmd == NULL || type_out == NULL) {
		return EQUITRACE_PARSE_NULL;
	}

	if (frame_len < EQUITRACE_HEADER_LENGTH + EQUITRACE_CRC_LENGTH) {
		return EQUITRACE_PARSE_TOO_SHORT;
	}

	if (frame[0] != EQUITRACE_MAGIC_0 || frame[1] != EQUITRACE_MAGIC_1) {
		return EQUITRACE_PARSE_BAD_MAGIC;
	}

	if (frame[2] != EQUITRACE_VERSION) {
		return EQUITRACE_PARSE_BAD_VERSION;
	}

	uint8_t type = frame[3];
	uint8_t payload_len = frame[6];

	if (type != EQUITRACE_HEARTBEAT &&
			type != EQUITRACE_E_STOP) {
		return EQUITRACE_PARSE_BAD_TYPE;
	}

	if (payload_len != sizeof(equitrace_lora_payload_t)) {
		return EQUITRACE_PARSE_BAD_PAYLOAD_LEN;
	}

	uint16_t expected_len =
			EQUITRACE_HEADER_LENGTH + payload_len + EQUITRACE_CRC_LENGTH;

	if (frame_len != expected_len) {
		return EQUITRACE_PARSE_BAD_FRAME_LEN;
	}

	uint16_t crc_rx =
			(uint16_t)frame[frame_len - 2] |
			((uint16_t)frame[frame_len - 1] << 8);

	uint16_t crc_calc = crc16_ccitt(frame, frame_len - 2);

	if (crc_rx != crc_calc) {
		return EQUITRACE_PARSE_BAD_CRC;
	}

	*type_out = type;
	memcpy(cmd, &frame[EQUITRACE_HEADER_LENGTH], sizeof(equitrace_lora_payload_t));

	return EQUITRACE_PARSE_OK;
}

uint8_t equitrace_try_parse_command_from_stream(uint8_t byte, equitrace_command_payload_t *cmd)
{
	// static because we only receive one byte per function call, but the function needs to remember
	// what has come before
	static uint8_t rx_buf[EQUITRACE_RX_BUFFER_SIZE];
	static uint16_t rx_len = 0;

	if (cmd == NULL) {
		return 1;
	}

	// append the new byte;
	if (rx_len < EQUITRACE_RX_BUFFER_SIZE) {
		rx_buf[rx_len++] = byte;
	} else {
		rx_len = 0;
		return 1;
	}


	// only try to parse when a full header received;
	while (rx_len >= EQUITRACE_HEADER_LENGTH) {

		uint16_t magic_pos = 0;

		// try to find the position of the magic bytes
		while (magic_pos + 1U < rx_len) {
			if (rx_buf[magic_pos] == EQUITRACE_MAGIC_0 &&
					rx_buf[magic_pos + 1U] == EQUITRACE_MAGIC_1) {
				break;
			}
			magic_pos++;
		}

		// No magic found, delete everything but in the Edgecase of .... 0xE0 (which could be the beginning
		// of a new byte we keep this byte;
		if (magic_pos + 1U >= rx_len) {
			if (rx_buf[rx_len - 1U] == EQUITRACE_MAGIC_0) {
				rx_buf[0] = EQUITRACE_MAGIC_0;
				rx_len = 1;
			} else {
				rx_len = 0;
			}
			return 1;
		}

		// remove the garbage before the magic
		if (magic_pos > 0U) {
			memmove(rx_buf, &rx_buf[magic_pos], rx_len - magic_pos);
			rx_len = (uint16_t)(rx_len - magic_pos);
		}

		if (rx_len < EQUITRACE_HEADER_LENGTH) {
			return 1;
		}

		// check version; if not remove 1 byte;
		if (rx_buf[2] != EQUITRACE_VERSION) {
			memmove(rx_buf, &rx_buf[1], rx_len - 1U);
			rx_len--;
			continue;
		}

		// measure payload length
		uint8_t payload_len = rx_buf[6];
		if (payload_len > MAX_PAYLOAD_LENGTH) {
			memmove(rx_buf, &rx_buf[1], rx_len - 1U);
			rx_len--;
			continue;
		}

		// calculate the whole length
		uint16_t frame_len =
				EQUITRACE_HEADER_LENGTH + payload_len + EQUITRACE_CRC_LENGTH;

		// and wait until the packet is complete
		if (rx_len < frame_len) {
			return 1;
		}

		// check for the type;
		if(rx_buf[3] == EQUITRACE_HEARTBEAT){
			if(equitrace_unpack_command(rx_buf, frame_len, cmd) == 0){
				memmove(rx_buf, &rx_buf[frame_len], rx_len - frame_len);
				rx_len = (uint16_t)(rx_len - frame_len);
				return 0;
			}

		}else{
			// validate package
			if (equitrace_unpack_command(rx_buf, frame_len, cmd) == 0) {
				memmove(rx_buf, &rx_buf[frame_len], rx_len - frame_len);
				rx_len = (uint16_t)(rx_len - frame_len);
				return 0;
			}
		}

		// remove any kaputte frames;
		memmove(rx_buf, &rx_buf[1], rx_len - 1U);
		rx_len--;
	}

	return 1;
}


