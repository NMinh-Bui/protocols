# Motor Control Protocol

This repository implements the binary protocol for a point-to-point UART link between an STM32 motor controller and a second board. The frame and streaming parser follow the design of MAVLink v1 with a project-specific wire format. [MAVLink packet serialization](https://mavlink.io/en/guide/serialization.html)

## Frame format

| Byte offset | Field | Size | Encoding |
| --- | --- | --- | --- |
| 0 | Start of frame | 1 byte | `0xA5` |
| 1 | Payload length (`N`) | 1 byte | Unsigned byte. The maximum is 240 payload bytes. |
| 2–5 | Sequence | 4 bytes | Unsigned 32-bit integer, little-endian |
| 6 | Message ID | 1 byte | Unsigned byte identifying the payload format |
| 7 to `6 + N` | Payload | `N` bytes | Defined per message. This field is absent when `N = 0`. |
| `7 + N` to `8 + N` | CRC | 2 bytes | CRC-16/MCRF4XX, low byte first |

The total frame length is `9 + N` bytes. Each endpoint increments its own transmit sequence for each frame and wraps from `0xFFFFFFFF` to `0x00000000`. An acknowledgement payload can carry the sequence of the original request.

### CRC

Every message uses CRC-16/MCRF4XX. The CRC input consists of the transmitted bytes from the payload length through the end of the payload. Parameters are polynomial `0x1021`, initial value `0xFFFF`, reflected input and output, and final XOR `0x0000`. The ASCII check string `123456789` produces `0x6F91` and is stored on the wire as `91 6F`. See the [MAVLink C checksum reference](https://github.com/mavlink/c_library_v1/blob/master/checksum.h).


## Commands and responses

All multi-byte payload fields use little-endian order. Signed fields use
two's complement. Per-motor commands start with a selection mask `u8`.
Bits 0–5 select M1–M6. Set at least one bit and leave bits 6–7 clear.
For example, `0x04` selects M3 and `0x3F` selects all six.

Commands with values include six fixed records in M1–M6 order. A sender
writes zeroes in unselected records. The controller ignores unselected
values and leaves the corresponding motors under their current commands.

| ID | Command | Payload in wire order |
| --- | --- | --- |
| `0x01` | [`KEEPALIVE`](Messages/Types/keepalive.h) | Empty. Returns a link-check ACK. |
| `0x02` | [`CLEAR_FAULT`](Messages/Types/clear_fault.h) | Empty. Clears the latched motor fault and leaves all motors stopped. |
| `0x03` | [`START_DEMO`](Messages/Types/start_demo.h) | Empty or one scenario ID byte. Empty and `00` select the default. `01` exercises M1 and `02` exercises M1 through M6 in order. |
| `0x04` | [`STOP`](Messages/Types/stop.h) | Exactly one byte, ASCII `S` (`0x53`). Stops all motors and cancels the demo. |
| `0x11` | [`SET_DUTY`](Messages/Types/set_duty.h) | Mask followed by six records of signed duty percent `i8` and duration in ms `u32` (31 bytes). Zero duty stops that motor. |
| `0x12` | [`SET_SPEED`](Messages/Types/set_speed.h) | Mask followed by six records of signed RPM target `i8` (−60 to +60) and duration in ms `u32` (31 bytes). Zero RPM stops that motor. |
| `0x13` | [`MOVE_RELATIVE`](Messages/Types/move_relative.h) | Mask followed by six records of signed displacement in degrees `i16` and maximum output-shaft RPM × 100 `u16` (25 bytes). Displacements are ±1–360°. A zero displacement requests no motion on a stopped, fault-free motor. |
| `0x14` | [`MOVE_ABSOLUTE`](Messages/Types/move_absolute.h) | Mask followed by six records of signed target in degrees `i16` and maximum output-shaft RPM × 100 `u16` (25 bytes). Targets use the current encoder zero. |
| `0x21` | [`SET_ENCODER_COUNTS`](Messages/Types/set_encoder_counts.h) | Mask followed by six counts-per-output-revolution values `u16` (13 bytes). Valid values are 100–20000. |
| `0x22` | [`SET_ENCODER_SIGN`](Messages/Types/set_encoder_sign.h) | Mask followed by six encoder signs `i8`, each +1 or −1 (7 bytes). |
| `0x23` | [`ZERO_ENCODER`](Messages/Types/zero_encoder.h) | Mask only (1 byte). Requests a position zero on each selected motor while stopped. |

Nonzero duty and speed commands accept 1–60,000 ms. Timing begins on the first
applied PWM and stops on the next 20 ms control cycle after expiry. A normal
expiry emits a stop event with fault code zero. The relative move controller
slows near its goal and uses its measured speed to reduce PWM at the ceiling.

Angle moves use calibrated output-shaft coordinates. Their speed ceiling is
500–8300 in RPM × 100. An absolute target ranges from −32768° to +32767° and
must be within 360° of the selected motor's current position. These are
accumulated angles, so a move from 360° to 450° travels 90° forward. A target
of 0° requests a move to the encoder zero. An already-reached target requires
no motion. `ZERO_ENCODER` establishes a new software zero.

An `ACK` reports the result of evaluating the request. For a per-motor
command that passes frame and sequence checks, the header result is 0.
Six result bytes follow in M1–M6 order. Unselected motors report `0xFF`.
For example, an invalid argument on a request selecting only M3 produces
`FF FF 03 FF FF FF`. Every other selected motor is evaluated independently.
`MOTION_EVENT` reports later drive transitions. STM32 emits one
`MOTOR_TELEMETRY` frame every 2 seconds.

| ID | Response or event | Payload in wire order |
| --- | --- | --- |
| `0x82` | [`MOTION_EVENT`](Messages/Types/motion_event.h) | Motor `u8`, direction `i8` (−1 reverse start, +1 forward start, 0 stop), fault `u8`, flags `u8`. |
| `0x84` | [`MOTOR_TELEMETRY`](Messages/Types/motor_telemetry.h) | Shared flags and fault, followed by six motor records. |
| `0xE0` | [`ACK`](Messages/Types/ack.h) | Request sequence `u32`, request ID `u8`, envelope result `u8` (6 bytes). An evaluated per-motor command appends six result bytes and `system_error_flags` `u16` (14 payload bytes, 23 frame bytes). |

The two little-endian system-error bytes are at ACK payload offsets 12–13.
Zero means there was no shared fault latched when the command was evaluated.
Bits 0 through 7 map to fault codes 1 through 8 in the table below. For example,
`0x0040` means the controller latched a no-encoder-motion fault. The current
firmware keeps one shared fault latched at a time. Bits 8–15 are reserved.
Global commands such as `STOP` and envelope errors keep the 6-byte ACK.

Telemetry starts with global flags `u8`, fault code `u8`, and fault source
motor `u8` (0 for a system-wide fault). Its six records follow in M1–M6 order.

| Record offset | Field |
| --- | --- |
| 0 | `position_deg_x100` `i64` |
| 8 | Signed measured RPM × 100 `i32` |
| 12 | Applied duty percent `u8` |
| 13 | Calibration flags `u8` |
| 14 | Active mode `u8` |
| 15 | `target_deg_x100` `i64` during position mode. Zero in other modes. |

Each motor record uses 23 bytes. The frame has 141 payload bytes and 150 total bytes. Mode values are 0 stopped,
1 duty, 2 speed, and 3 position. Calibration flags 0 and 1 indicate counts and
sign. STM32 uses both calibration values to convert counts to signed hundredths
of a degree relative to the current encoder zero. For example, `-1234` represents
−12.34°. Angle fields are zero when either calibration is missing. Bit 2 of
global flags indicates Dry Run in telemetry and motion events. In Dry Run, RPM
and position come from the simulated encoder. Use the matching firmware and
desktop tester. The STM32 accepts requests below `0x80` and ignores
incoming frames in the response and event range (`0x80`–`0xFF`).
Unassigned IDs are reserved.

| Result | Meaning | Fault | Meaning |
| --- | --- | --- | --- |
| 0 | OK | 0 | None |
| 1 | Bad payload length, fixed value, or motor mask | 1 | UART receive failure |
| 2 | Unsupported request ID | 2 | Motor worker timeout |
| 3 | Invalid argument | 3 | Motor start timeout |
| 4 | Motor or demo busy | 4 | Position move timeout |
| 5 | Fault latched | 5 | Shaft did not stop before reversing |
| 6 | Encoder calibration required | 6 | Encoder direction mismatch |
| 7 | Sequence reused with different contents | 7 | No encoder motion |
| 8 | Stale sequence outside the retry history | 8 | Demo step could not start |
| 255 | Motor not selected | | |

### Receive and retry behavior

- The STM32 acts on a request only after receiving a complete frame with valid
  CRC and validating the payload layout. A bad CRC gets no ACK. A malformed
  payload or unsupported ID gets a 6-byte ACK with the error. An incomplete
  frame is discarded after 50 ms of observed serial idle.
- Use increasing 32-bit sequence values for new requests. Retry a timed-out
  control request with its original sequence and payload. The STM32 retains the
  last eight control results and checks sequence order with wraparound. A retry
  in that window returns the original motor results and system flags.
  The mask and the selected fields must match. Unselected values are ignored.
  A valid `STOP` takes effect regardless of sequence order.
- Telemetry runs independently of commands and may skip a period during TX
  congestion. A new motor-control request cancels the pending automatic demo.
- On a sender restart, resume the previous request sequence or reset the STM32
  with motor power off to start a new session. The STM32 starts with an empty
  retry history after reset.
- If TX fills, the STM32 can drop a complete reply or event. Pace commands by
  waiting for the ACK. The next telemetry frame provides a fresh snapshot after missed events.

## USB dry-run test

Set `APP_DRY_RUN = 1` in the STM32 project and connect the ST-LINK virtual
COM port at 115200 baud, 8N1 with no flow control. Open the updated C# tester
and watch the six-motor telemetry arrive automatically. Use **Set PWM duty**
with only M1 checked, set to 20% for 3000 ms. The ACK shows the result
for each motor. A completed timed move emits a stop event with fault code zero.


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
    └── Types/
        ├── move_absolute.h    MOVE_ABSOLUTE command definition
        ├── set_duty.h         SET_DUTY command definition
        ├── stop.h             STOP command definition
        ├── motor_telemetry.h  Six-motor telemetry payload and codec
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
