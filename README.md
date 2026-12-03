# QR Code Generator

A QR code generator implemented in C++.
A small C++ project I built out of curiosity and for fun, exploring how QR codes actually work.
Instead of relying on an existing QR generation library, I wanted to understand the process and implement the core QR code generation steps myself. It was a fun little project that helped me explore concepts like data encoding, error correction, masking, and QR code structure.

## Features

- Generates QR codes from a text input.
- Supports QR Code versions 1–5.
- Supports Error Correction level L.
- Supports mask pattern 0.
- Automatically selects the QR version based on input length.
- Uses modular functions for QR code generation.

## Dependencies

- C++
- [stb_image_write](https://github.com/nothings/stb)

## Build and Run

Compile the c++ file:

```bash
g++ qr_generator.cpp -o qr_generator
```

Run it:

```bash
./qr_generator
```

## Current Limitations

- Supports Error Correction Level L only.
- Supports mask pattern 0 only.
- Supports QR Versions 1–5 only.

More Qr versions, masking patterns and error corrections might be added in future if i visit this project again.
