# Motor Control Protocol

This repository implements the binary protocol for a point-to-point UART link between an STM32 motor controller and a second board. The frame and streaming parser follow the design of MAVLink v1 with a project-specific wire format. [MAVLink packet serialization](https://mavlink.io/en/guide/serialization.html)

## Frame format

| Byte offset | Field | Size | Encoding |
| --- | --- | --- | --- |
| 0 | Start of frame | 1 byte | `0xA5` |
| 1 | Payload length (`N`) | 1 byte | Unsigned byte. The initial limit is 64 payload bytes. |
| 2–5 | Sequence | 4 bytes | Unsigned 32-bit integer, little-endian |
| 6 | Message ID | 1 byte | Unsigned byte identifying the payload format |
| 7 to `6 + N` | Payload | `N` bytes | Defined per message. This field is absent when `N = 0`. |
| `7 + N` to `8 + N` | CRC | 2 bytes | CRC-16/MCRF4XX, low byte first |

The total frame length is `9 + N` bytes. Each endpoint increments its own transmit sequence for each frame and wraps from `0xFFFFFFFF` to `0x00000000`. An acknowledgement payload can carry the sequence of the original request.

### CRC

Every message uses CRC-16/MCRF4XX. The CRC input consists of the transmitted bytes from the payload length through the end of the payload. Parameters are polynomial `0x1021`, initial value `0xFFFF`, reflected input and output, and final XOR `0x0000`. The ASCII check string `123456789` produces `0x6F91` and is stored on the wire as `91 6F`. See the [MAVLink C checksum reference](https://github.com/mavlink/c_library_v1/blob/master/checksum.h).


## Commands and responses

All multi-byte payload fields use little-endian order. Signed fields use
two's complement. Motor IDs are 1–6, with 0 meaning all where indicated.

| ID | Command | Payload in wire order |
| --- | --- | --- |
| `0x01` | [`SET_DUTY`](Messages/set_duty.h) | Motor `u8`, signed duty percent `i8`. Zero stops that motor. Active duty magnitude is 5–80%. |
| `0x02` | [`MOVE_RELATIVE`](Messages/move_relative.h) | Motor `u8`, signed output-shaft degrees `i16`. Range ±1–360. Uses configured position duty limits. |
| `0x03` | [`STOP`](Messages/stop.h) | Exactly one byte, ASCII `S` (`0x53`). Stops all motors and cancels the demo. |
| `0x04` | [`KEEPALIVE`](Messages/keepalive.h) | Motor `u8`. Use 0 for all. Refreshes the 10-second timeout for active duty or RPM commands. |
| `0x05` | [`GET_STATUS`](Messages/get_status.h) | Motor `u8`. Use 0 for all. Returns one snapshot per requested motor. |
| `0x06` | [`CLEAR_FAULT`](Messages/clear_fault.h) | Empty. Clears the latched motor fault and leaves all motors stopped. |
| `0x07` | [`SET_SPEED`](Messages/set_speed.h) | Motor `u8`, signed RPM target `i8` from −60 to +60. Zero stops that motor. |
| `0x08` | [`SET_ENCODER_COUNTS`](Messages/set_encoder_counts.h) | Motor `u8`, counts per output revolution `u16` from 100 to 20000. |
| `0x09` | [`SET_ENCODER_SIGN`](Messages/set_encoder_sign.h) | Motor `u8`, encoder sign `i8` of +1 or −1. |
| `0x0A` | [`ZERO_ENCODER`](Messages/zero_encoder.h) | Motor `u8`. Zeroes the encoder position while stopped. |
| `0x0B` | [`START_DEMO`](Messages/start_demo.h) | Empty. Starts the configured sequence when its preconditions are met. |

The STM32 transmits the following message types. An `ACK` reports the result
of processing a request. `MOTION_EVENT` reports drive transitions, and a status
query returns the current motion and fault state.

| ID | Response or event | Payload in wire order |
| --- | --- | --- |
| `0x80` | [`ACK`](Messages/ack.h) | Request sequence `u32`, request ID `u8`, result `u8`. |
| `0x81` | [`MOTOR_STATUS`](Messages/motor_status.h) | Request sequence `u32`, motor `u8`, mode `u8`, duty percent `u8`, direction `i8`, RPM × 100 `i32`, raw position `i64`, target count `i64`, counts per revolution `u16`, flags `u8`, fault `u8`, fault source motor `u8` (0 for a system-wide fault). |
| `0x82` | [`MOTION_EVENT`](Messages/motion_event.h) | Motor `u8`, direction `i8` (−1 reverse start, +1 forward start, 0 stop), fault `u8`, flags `u8`. |

Mode values are 0 stopped, 1 duty, 2 speed, and 3 position. Flag bits 0 and 1
indicate count and sign calibration in status replies. Bit 2 indicates Dry Run
in status replies and motion events.

| Result | Meaning | Fault | Meaning |
| --- | --- | --- | --- |
| 0 | OK | 0 | None |
| 1 | Bad payload length or fixed value | 1 | UART receive failure |
| 2 | Unsupported request ID | 2 | Motor worker timeout |
| 3 | Invalid argument | 3 | Duty or RPM command timeout |
| 4 | Motor or demo busy | 4 | Position move timeout |
| 5 | Fault latched | 5 | Shaft did not stop before reversing |
| 6 | Encoder calibration required | 6 | Encoder direction mismatch |
| 7 | Sequence reused with different contents | 7 | No encoder motion |
| 8 | Stale sequence outside the retry history | 8 | Demo step could not start |

### Receive and retry behavior

- The STM32 acts on a request only after receiving a complete frame with valid
  CRC and validating the message payload. An incomplete frame is discarded
  after 50 ms of observed serial idle. Send each frame as a continuous byte span.
- Use increasing 32-bit sequence values for new requests. Retry a timed-out
  control request with its original sequence and payload. The STM32 retains the
  last eight control results and checks sequence order with wraparound. A retry
  in that window returns the previous result and has no repeated motor effect.
  A valid `STOP` takes effect regardless of sequence order.
- A fresh `GET_STATUS` snapshot is available on every valid request, including
  retries. It leaves the pending automatic demo alone. A new control request
  cancels the pending automatic demo. A `GET_STATUS` response queues the ACK
  and its snapshots together.
- On a sender restart, resume the previous request sequence or reset the STM32
  with motor power off to start a new session. The STM32 starts with an empty
  retry history after reset. Use a fresh sequence for each keepalive.
- If TX fills, the STM32 can drop a complete reply or event. Pace commands by
  waiting for the ACK. Query status for a current snapshot after missed events.

## USB dry-run test

Set `APP_DRY_RUN = 1` in the STM32 project. In Hercules open the ST-LINK
Virtual COM Port at 115200 baud, 8N1, with no flow control. Enable **HEX** next
to the Send field and send each row once, in order, after reset. Wait for the
ACK before sending the next command. The motor timeout is 10 seconds.

| Request | Bytes to send |
| --- | --- |
| Clear fault and cancel the pending automatic demo | `A5 00 01 00 00 00 06 02 66` |
| Set M1 to +20% duty | `A5 02 02 00 00 00 01 01 14 F9 55` |
| Get M1 status | `A5 01 03 00 00 00 05 01 16 8F` |
| Stop all motors | `A5 01 04 00 00 00 03 53 80 B6` |

Set the receive pane to hex display to see response frames beginning with `A5`.
The message ID is byte 6, counting from zero. Look for `80` for an ACK, `81`
for status, and `82` for a motion event.

## Source layout

```text
protocols/
├── protocol.h        Frame and streaming parser API
├── protocol.c        Frame encoding, CRC, and byte-by-byte parsing
├── wire.h            Little-endian field helpers
└── Messages/
    ├── motor_messages.h   Umbrella header for all messages
    ├── motor_messages.c   Command registry and shared command codec
    ├── message_support.h  Shared types and wire helpers
    ├── set_duty.h         SET_DUTY command definition
    ├── stop.h             STOP command definition
    ├── motor_status.h     MOTOR_STATUS payload and codec
    └── ...                One header for each remaining message
```

Each message header owns its ID, payload length, and field definitions.
The command registry uses those definitions to encode and decode requests.
Response headers contain their own payload types and codecs.

For another board, compile `protocol.c` and `Messages/motor_messages.c` and
include `Messages/motor_messages.h`. Use `MotorMessage_EncodeCommand()` and
`Protocol_Encode()` to build a frame. Give received bytes to
`Protocol_PushByte()` in order and decode the completed frame with the
corresponding message codec. Both source files use the C standard library.
