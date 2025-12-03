#ifndef ZIGBEE_LINK_PROTOCOL_H_
#define ZIGBEE_LINK_PROTOCOL_H_

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ZB_LINK_PREAMBLE 0xA5
#define ZB_LINK_VERSION 0x01
#define ZB_LINK_MAX_PAYLOAD 256

typedef enum {
  ZB_LINK_MSG_HELLO = 0x01,
  ZB_LINK_MSG_HEARTBEAT = 0x02,
  ZB_LINK_MSG_HANDSHAKE = 0x03,
  ZB_LINK_MSG_ZB_SIGNAL = 0x10,
  ZB_LINK_MSG_DEVICE_ANNOUNCE = 0x11,
  ZB_LINK_MSG_ATTR_UPDATE = 0x20,
  ZB_LINK_MSG_COMMAND = 0x80,
} zb_link_msg_type_t;

typedef struct {
  uint8_t type;
  uint16_t payload_len;
  uint8_t payload[ZB_LINK_MAX_PAYLOAD];
} zb_link_frame_t;

typedef enum {
  ZB_LINK_ROLE_HUB = 0x01,
  ZB_LINK_ROLE_ZIGBEE_COPROC = 0x02,
} zb_link_role_t;

#define ZB_LINK_HANDSHAKE_FLAG_FLOW_CTRL 0x01

typedef struct __attribute__((packed)) {
  uint8_t version;
  uint8_t role;
  uint8_t flags;
  uint8_t secret;
  uint32_t baud_rate;
} zb_link_handshake_t;

static inline uint16_t zb_link_crc16(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; ++i) {
    crc ^= (uint16_t)data[i] << 8;
    for (int bit = 0; bit < 8; ++bit) {
      if (crc & 0x8000) {
        crc = (crc << 1) ^ 0x1021;
      } else {
        crc <<= 1;
      }
    }
  }
  return crc;
}

static inline size_t zb_link_encode_frame(uint8_t* out_buf, size_t out_len, const zb_link_frame_t* frame) {
  if (!out_buf || !frame) {
    return 0;
  }
  if (frame->payload_len > ZB_LINK_MAX_PAYLOAD) {
    return 0;
  }
  const size_t total = 1 + 1 + 1 + 2 + frame->payload_len + 2;
  if (out_len < total) {
    return 0;
  }

  size_t offset = 0;
  out_buf[offset++] = ZB_LINK_PREAMBLE;
  out_buf[offset++] = ZB_LINK_VERSION;
  out_buf[offset++] = frame->type;
  out_buf[offset++] = (uint8_t)((frame->payload_len >> 8) & 0xFF);
  out_buf[offset++] = (uint8_t)(frame->payload_len & 0xFF);
  if (frame->payload_len) {
    memcpy(&out_buf[offset], frame->payload, frame->payload_len);
  }
  offset += frame->payload_len;
  const uint16_t crc = zb_link_crc16(out_buf, offset);
  out_buf[offset++] = (uint8_t)((crc >> 8) & 0xFF);
  out_buf[offset++] = (uint8_t)(crc & 0xFF);
  return offset;
}

static inline bool zb_link_try_parse(const uint8_t* data, size_t len, zb_link_frame_t* out_frame) {
  if (!data || !out_frame || len < 7) {
    return false;
  }
  if (data[0] != ZB_LINK_PREAMBLE) {
    return false;
  }
  const uint8_t version = data[1];
  if (version != ZB_LINK_VERSION) {
    return false;
  }
  const uint8_t type = data[2];
  const uint16_t payload_len = ((uint16_t)data[3] << 8) | data[4];
  const size_t total = 1 + 1 + 1 + 2 + payload_len + 2;
  if (len < total || payload_len > ZB_LINK_MAX_PAYLOAD) {
    return false;
  }
  const uint16_t expected_crc = ((uint16_t)data[total - 2] << 8) | data[total - 1];
  const uint16_t actual_crc = zb_link_crc16(data, total - 2);
  if (expected_crc != actual_crc) {
    return false;
  }
  out_frame->type = type;
  out_frame->payload_len = payload_len;
  if (payload_len) {
    memcpy(out_frame->payload, &data[5], payload_len);
  }
  return true;
}

#ifdef __cplusplus
}
#endif

#endif  // ZIGBEE_LINK_PROTOCOL_H_
