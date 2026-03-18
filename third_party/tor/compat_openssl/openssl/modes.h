/* Compat shim: OpenSSL modes.h for builds using BoringSSL.
   Provides CRYPTO_ctr128_encrypt which Tor's aes_openssl.c needs
   but BoringSSL doesn't export in a public header. */
#ifndef OPENSSL_MODES_H_COMPAT_
#define OPENSSL_MODES_H_COMPAT_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*block128_f)(const unsigned char in[16],
                           unsigned char out[16],
                           const void *key);

void CRYPTO_ctr128_encrypt(const unsigned char *in, unsigned char *out,
                           size_t len, const void *key,
                           unsigned char ivec[16],
                           unsigned char ecount_buf[16], unsigned int *num,
                           block128_f block);

#ifdef __cplusplus
}
#endif

#endif /* OPENSSL_MODES_H_COMPAT_ */
