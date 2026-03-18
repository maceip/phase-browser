/* Compatibility implementation of CRYPTO_ctr128_encrypt for BoringSSL.
   BoringSSL only provides CRYPTO_ctr128_encrypt_ctr32 (internal).
   This provides the OpenSSL-compatible CRYPTO_ctr128_encrypt that
   Tor's aes_openssl.c expects. */

#include <string.h>
#include <stdint.h>

typedef void (*block128_f)(const unsigned char in[16],
                           unsigned char out[16],
                           const void *key);

/* Increment a 128-bit counter stored in big-endian byte order. */
static void ctr128_inc(unsigned char *counter)
{
    unsigned int n = 16, c = 1;
    do {
        --n;
        c += counter[n];
        counter[n] = (unsigned char)c;
        c >>= 8;
    } while (n);
}

void CRYPTO_ctr128_encrypt(const unsigned char *in, unsigned char *out,
                           size_t len, const void *key,
                           unsigned char ivec[16],
                           unsigned char ecount_buf[16], unsigned int *num,
                           block128_f block)
{
    unsigned int n = *num;

    while (n && len) {
        *(out++) = *(in++) ^ ecount_buf[n];
        --len;
        n = (n + 1) % 16;
    }

    while (len >= 16) {
        (*block)(ivec, ecount_buf, key);
        ctr128_inc(ivec);
        /* XOR 16 bytes at a time */
        for (unsigned int i = 0; i < 16; i++)
            out[i] = in[i] ^ ecount_buf[i];
        len -= 16;
        out += 16;
        in += 16;
        n = 0;
    }

    if (len) {
        (*block)(ivec, ecount_buf, key);
        ctr128_inc(ivec);
        while (len--) {
            out[n] = in[n] ^ ecount_buf[n];
            ++n;
        }
    }

    *num = n;
}
