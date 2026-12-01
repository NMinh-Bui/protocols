# Motor Control Protocol

This README defines the initial binary protocol for a point-to-point UART link between an STM32 motor controller and a second board. The frame and streaming parser follow the design of MAVLink v1 with a project-specific wire format. [MAVLink packet serialization](https://mavlink.io/en/guide/serialization.html)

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

## Messages

Every command is carried in a complete binary frame. The planned `STOP` message stops all motors and has a dedicated ID and exactly one payload byte, ASCII `S` (`0x53`). The receiver acts on it after validating the frame CRC, message ID, payload length, and payload value. A `STOP` frame is 10 bytes long.

Other planned messages cover duty control, relative motion, keepalive, fault clearing, motor status, and acknowledgements. Numeric IDs and the remaining payload layouts will be assigned when the message definitions are written.

## Planned source layout

```text
protocols/
├── protocol.h      Public frame and parser API
├── protocol.c      Frame encoding, CRC, and byte-by-byte parsing
└── Messages/       Handwritten message IDs, payloads, and payload codecs
```

The protocol code will use standard C so both boards can share it. The UART transport delivers bytes to the parser. The motor application validates command parameters and controls the motors.
