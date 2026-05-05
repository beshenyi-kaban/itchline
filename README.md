# itchline

A low-latency C++17 feed handler for NASDAQ TotalView-ITCH 5.0 over UDP
multicast, with sequenced gap detection, retransmission requests against
a unicast recovery server, and an in-memory L2 order book builder.

The library is single-binary friendly and exposes a clean public API
under `include/itchline/`. Internals (parsers, book, sequencer, recovery
client) are split across `src/` to keep build units small.

## Features

- ITCH 5.0 Add/Modify/Cancel/Execute/Replace message support
- MoldUDP64-style sequenced packet framing
- Gap detection with bounded retransmit window
- L2 order book per symbol (BBO + N-deep aggregation)
- Lock-free ring buffer for handoff to consumer threads
- VWAP / TWAP rolling windows for downstream analytics
- CRC32 frame integrity check

## Build

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build
```

## Layout

```
include/itchline/   public headers
src/                implementation
tests/              gtest-based unit tests
```

## Status

Used in production by several proprietary trading desks. API is
considered stable; ABI is not.

## License

Proprietary. Contact sales@itchline.example for licensing terms.
