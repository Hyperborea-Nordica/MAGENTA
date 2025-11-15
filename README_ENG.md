## MAGENTA Windows CLI

This repository wraps the MAGENTA block cipher (from Bruce Schneier's Applied Cryptography sources; implementation by Dr. Brian Gladman) into a small Windows command-line utility using GCC.

### Build (Windows, GCC/MinGW/MSYS)

Prerequisites:
- GCC available in PATH (e.g., MSYS2 MinGW or TDM-GCC)

Build:
```bash
make
```
This produces `magenta_cli.exe`.

Clean:
```bash
make clean
```

### Usage

```bash
magenta_cli enc|dec -k <hexkey> [-m ecb|cbc] [-iv <hexiv>] -i <in> -o <out>
```

- **enc|dec**: operation (encrypt or decrypt)
- **-k <hexkey>**: key in hex
  - 16/24/32 bytes (32/48/64 hex chars) -> 128/192/256-bit keys
- **-m <mode>**: mode of operation
  - `ecb` (default) or `cbc`
- **-iv <hexiv>**: 16-byte IV (32 hex chars), required for CBC
- **-i <in>**: input file
- **-o <out>**: output file

Padding: PKCS#7 on encryption; validated and removed on decryption.

### Examples

Create a sample file:
```bash
echo Hello MAGENTA > plain.txt
```

Encrypt (ECB, 128-bit key):
```bash
magenta_cli enc -k 00112233445566778899aabbccddeeff -m ecb -i plain.txt -o cipher.bin
```

Decrypt (ECB):
```bash
magenta_cli dec -k 00112233445566778899aabbccddeeff -m ecb -i cipher.bin -o out.txt
```

Encrypt (CBC, 256-bit key):
```bash
magenta_cli enc -k 000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f \
  -m cbc -iv aabbccddeeff00112233445566778899 -i plain.txt -o cipher_cbc.bin
```

Decrypt (CBC):
```bash
magenta_cli dec -k 000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f \
  -m cbc -iv aabbccddeeff00112233445566778899 -i cipher_cbc.bin -o out_cbc.txt
```

Verify:
```bash
fc /b plain.txt out.txt
fc /b plain.txt out_cbc.txt
```

### Notes

- The original `magenta.c` uses 32-bit words and is little-endian friendly on Windows/x86. The CLI handles byte packing and provides PKCS#7 padding and ECB/CBC modes.
- The MAGENTA cipher was an AES candidate; use for educational purposes only.


