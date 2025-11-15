#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
// Avoid including std_defs.h macros to prevent macro expansion issues here
typedef unsigned long   u4byte;

// magenta.c provides these symbols
extern char **cipher_name(void);
extern u4byte *set_key(const u4byte in_key[], const u4byte key_len);
extern void encrypt(const u4byte in_blk[4], u4byte out_blk[4]);
extern void decrypt(const u4byte in_blk[4], u4byte out_blk[4]);

typedef enum { MODE_ECB = 0, MODE_CBC = 1 } cipher_mode_t;

static int hex_to_bytes(const char *hex, uint8_t *out, size_t out_max, size_t *out_len)
{
    size_t len = strlen(hex);
    if(len % 2 != 0) return -1;
    size_t n = len / 2;
    if(n > out_max) return -1;
    for(size_t i = 0; i < n; ++i)
    {
        char c1 = hex[2 * i], c2 = hex[2 * i + 1];
        int v1 = (c1 >= '0' && c1 <= '9') ? (c1 - '0') : (c1 >= 'a' && c1 <= 'f') ? (c1 - 'a' + 10) : (c1 >= 'A' && c1 <= 'F') ? (c1 - 'A' + 10) : -1;
        int v2 = (c2 >= '0' && c2 <= '9') ? (c2 - '0') : (c2 >= 'a' && c2 <= 'f') ? (c2 - 'a' + 10) : (c2 >= 'A' && c2 <= 'F') ? (c2 - 'A' + 10) : -1;
        if(v1 < 0 || v2 < 0) return -1;
        out[i] = (uint8_t)((v1 << 4) | v2);
    }
    if(out_len) *out_len = n;
    return 0;
}

static u4byte load_le_u32(const uint8_t *p)
{
    return (u4byte)p[0] | ((u4byte)p[1] << 8) | ((u4byte)p[2] << 16) | ((u4byte)p[3] << 24);
}

static void store_le_u32(uint8_t *p, u4byte v)
{
    p[0] = (uint8_t)(v);
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void block_encrypt(const uint8_t in[16], uint8_t out[16])
{
    u4byte in_blk[4], out_blk[4];
    in_blk[0] = load_le_u32(in + 0);
    in_blk[1] = load_le_u32(in + 4);
    in_blk[2] = load_le_u32(in + 8);
    in_blk[3] = load_le_u32(in + 12);
    encrypt(in_blk, out_blk);
    store_le_u32(out + 0, out_blk[0]);
    store_le_u32(out + 4, out_blk[1]);
    store_le_u32(out + 8, out_blk[2]);
    store_le_u32(out + 12, out_blk[3]);
}

static void block_decrypt(const uint8_t in[16], uint8_t out[16])
{
    u4byte in_blk[4], out_blk[4];
    in_blk[0] = load_le_u32(in + 0);
    in_blk[1] = load_le_u32(in + 4);
    in_blk[2] = load_le_u32(in + 8);
    in_blk[3] = load_le_u32(in + 12);
    decrypt(in_blk, out_blk);
    store_le_u32(out + 0, out_blk[0]);
    store_le_u32(out + 4, out_blk[1]);
    store_le_u32(out + 8, out_blk[2]);
    store_le_u32(out + 12, out_blk[3]);
}

static void xor_block(uint8_t *dst, const uint8_t *src)
{
    for(int i = 0; i < 16; ++i) dst[i] ^= src[i];
}

static void usage(const char *prog)
{
    fprintf(stderr,
        "Usage: %s enc|dec -k <hexkey> [-m ecb|cbc] [-iv <hexiv>] -i <in> -o <out>\n"
        "\n"
        "Options:\n"
        "  enc|dec           Encrypt or decrypt\n"
        "  -k <hexkey>       Key in hex (16/24/32 bytes => 128/192/256-bit)\n"
        "  -m <mode>         Mode: ecb (default) or cbc\n"
        "  -iv <hexiv>       IV in hex (16 bytes), required for CBC\n"
        "  -i <infile>       Input file\n"
        "  -o <outfile>      Output file\n",
        prog);
}

int main(int argc, char **argv)
{
    if(argc < 2)
    {
        usage(argv[0]);
        return 1;
    }

    int encrypt_flag = -1; // 1 enc, 0 dec
    if(strcmp(argv[1], "enc") == 0) encrypt_flag = 1; else if(strcmp(argv[1], "dec") == 0) encrypt_flag = 0; else { usage(argv[0]); return 1; }

    const char *hexkey = NULL;
    const char *mode_str = "ecb";
    const char *hexiv = NULL;
    const char *in_path = NULL;
    const char *out_path = NULL;

    for(int i = 2; i < argc; ++i)
    {
        if(strcmp(argv[i], "-k") == 0 && i + 1 < argc) { hexkey = argv[++i]; }
        else if(strcmp(argv[i], "-m") == 0 && i + 1 < argc) { mode_str = argv[++i]; }
        else if(strcmp(argv[i], "-iv") == 0 && i + 1 < argc) { hexiv = argv[++i]; }
        else if(strcmp(argv[i], "-i") == 0 && i + 1 < argc) { in_path = argv[++i]; }
        else if(strcmp(argv[i], "-o") == 0 && i + 1 < argc) { out_path = argv[++i]; }
        else { usage(argv[0]); return 1; }
    }

    if(!hexkey || !in_path || !out_path) { usage(argv[0]); return 1; }

    cipher_mode_t mode = MODE_ECB;
    if(strcmp(mode_str, "cbc") == 0) mode = MODE_CBC; else if(strcmp(mode_str, "ecb") != 0) { fprintf(stderr, "Unknown mode: %s\n", mode_str); return 1; }

    uint8_t key_bytes[32]; size_t key_len = 0;
    if(hex_to_bytes(hexkey, key_bytes, sizeof(key_bytes), &key_len) != 0 || (key_len != 16 && key_len != 24 && key_len != 32))
    {
        fprintf(stderr, "Invalid key; expected 32/48/64 hex chars.\n");
        return 1;
    }

    uint8_t iv[16];
    if(mode == MODE_CBC)
    {
        size_t iv_len = 0;
        if(!hexiv || hex_to_bytes(hexiv, iv, sizeof(iv), &iv_len) != 0 || iv_len != 16)
        {
            fprintf(stderr, "CBC mode requires 32 hex-char IV.\n");
            return 1;
        }
    }

    // Prepare key words (little-endian packing)
    u4byte key_words[8] = {0};
    for(size_t i = 0; i < key_len / 4; ++i)
        key_words[i] = load_le_u32(key_bytes + 4 * i);

    set_key(key_words, (u4byte)(key_len * 8));

    FILE *fi = fopen(in_path, "rb");
    if(!fi) { perror("open input"); return 1; }
    FILE *fo = fopen(out_path, "wb");
    if(!fo) { perror("open output"); fclose(fi); return 1; }

    uint8_t in_blk[16], out_blk[16], cbc_vec[16];
    size_t nread;

    if(encrypt_flag)
    {
        if(mode == MODE_CBC) memcpy(cbc_vec, iv, 16);
        for(;;)
        {
            nread = fread(in_blk, 1, 16, fi);
            if(nread == 16)
            {
                if(mode == MODE_CBC) xor_block(in_blk, cbc_vec);
                block_encrypt(in_blk, out_blk);
                if(mode == MODE_CBC) memcpy(cbc_vec, out_blk, 16);
                if(fwrite(out_blk, 1, 16, fo) != 16) { perror("write"); fclose(fi); fclose(fo); return 1; }
            }
            else
            {
                // padding
                uint8_t pad = (uint8_t)(16 - nread);
                for(size_t i = nread; i < 16; ++i) in_blk[i] = pad;
                if(mode == MODE_CBC) xor_block(in_blk, cbc_vec);
                block_encrypt(in_blk, out_blk);
                if(fwrite(out_blk, 1, 16, fo) != 16) { perror("write"); fclose(fi); fclose(fo); return 1; }
                break;
            }
        }
    }
    else
    {
        if(mode == MODE_CBC) memcpy(cbc_vec, iv, 16);
        long start_pos = ftell(fi);
        fseek(fi, 0, SEEK_END);
        long total = ftell(fi);
        fseek(fi, start_pos, SEEK_SET);
        if(total < 16 || (total % 16) != 0)
        {
            fprintf(stderr, "Ciphertext size must be a positive multiple of 16.\n");
            fclose(fi); fclose(fo); return 1;
        }
        long remaining = total;
        while(remaining > 16)
        {
            if(fread(in_blk, 1, 16, fi) != 16) { perror("read"); fclose(fi); fclose(fo); return 1; }
            block_decrypt(in_blk, out_blk);
            if(mode == MODE_CBC)
            {
                xor_block(out_blk, cbc_vec);
                memcpy(cbc_vec, in_blk, 16);
            }
            if(fwrite(out_blk, 1, 16, fo) != 16) { perror("write"); fclose(fi); fclose(fo); return 1; }
            remaining -= 16;
        }
        // last block with padding removal
        if(fread(in_blk, 1, 16, fi) != 16) { perror("read"); fclose(fi); fclose(fo); return 1; }
        block_decrypt(in_blk, out_blk);
        if(mode == MODE_CBC) xor_block(out_blk, cbc_vec);
        uint8_t pad = out_blk[15];
        if(pad == 0 || pad > 16)
        {
            fprintf(stderr, "Invalid padding.\n"); fclose(fi); fclose(fo); return 1;
        }
        for(size_t i = 16 - pad; i < 16; ++i) if(out_blk[i] != pad) { fprintf(stderr, "Invalid padding.\n"); fclose(fi); fclose(fo); return 1; }
        if(fwrite(out_blk, 1, 16 - pad, fo) != 16 - pad) { perror("write"); fclose(fi); fclose(fo); return 1; }
    }

    fclose(fi);
    fclose(fo);
    return 0;
}


