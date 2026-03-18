/* platform_stubs.c — Stubs for platform/library gaps only.
   NOT relay/server stubs — those are now compiled from the real module sources. */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ── LZMA stubs (disabled in orconfig) ──────────────────────────── */
void tor_lzma_init(void) {}
size_t tor_lzma_get_total_allocation(void) { return 0; }
void tor_lzma_compress_free_(void *state) { (void)state; }
void *tor_lzma_compress_new(int compress, int method, int level) {
  (void)compress; (void)method; (void)level; return NULL;
}
int tor_lzma_compress_process(void *state, const char **in, size_t *in_len,
                              char **out, size_t *out_len, int finish) {
  (void)state; (void)in; (void)in_len; (void)out; (void)out_len; (void)finish;
  return -1;
}
size_t tor_lzma_compress_state_size(const void *state) { (void)state; return 0; }
const char *tor_lzma_get_header_version_str(void) { return NULL; }
const char *tor_lzma_get_version_str(void) { return "disabled"; }
int tor_lzma_method_supported(void) { return 0; }

/* ── ZSTD stubs (disabled in orconfig) ──────────────────────────── */
void tor_zstd_init(void) {}
void tor_zstd_warn_if_version_mismatched(void) {}
size_t tor_zstd_get_total_allocation(void) { return 0; }
void tor_zstd_compress_free_(void *state) { (void)state; }
void *tor_zstd_compress_new(int compress, int method, int level) {
  (void)compress; (void)method; (void)level; return NULL;
}
int tor_zstd_compress_process(void *state, const char **in, size_t *in_len,
                              char **out, size_t *out_len, int finish) {
  (void)state; (void)in; (void)in_len; (void)out; (void)out_len; (void)finish;
  return -1;
}
size_t tor_zstd_compress_state_size(const void *state) { (void)state; return 0; }
const char *tor_zstd_get_header_version_str(void) { return NULL; }
const char *tor_zstd_get_version_str(void) { return "disabled"; }
int tor_zstd_method_supported(void) { return 0; }

/* ── Windows-only stub ──────────────────────────────────────────── */
#if !defined(_WIN32)
#include "lib/subsys/subsys.h"
const subsys_fns_t sys_winprocess = {
  .name = "winprocess",
  .location = __FILE__,
  .supported = false,
  .level = -100,
  .initialize = NULL,
};
#endif

/* ── readpassphrase (not in Android NDK bionic) ─────────────────── */
#if defined(__ANDROID__)
char *readpassphrase(const char *prompt, char *buf, size_t bufsiz, int flags) {
  (void)prompt; (void)flags;
  if (buf && bufsiz > 0) buf[0] = '\0';
  return buf;
}
#endif

/* ── BoringSSL compat: EC_GFp methods ───────────────────────────── */
/* BoringSSL has EC_GFp_mont_method on some platforms but not all.
   On Windows, none of these exist. On Android/Linux, mont exists but
   simple/nist don't. Use weak symbols on ELF, explicit stubs on Windows. */
#include <openssl/ec.h>
#if defined(_WIN32)
const EC_METHOD *EC_GFp_simple_method(void) { return NULL; }
const EC_METHOD *EC_GFp_mont_method(void) { return NULL; }
const EC_METHOD *EC_GFp_nist_method(void) { return NULL; }
#else
__attribute__((weak)) const EC_METHOD *EC_GFp_simple_method(void) { return NULL; }
__attribute__((weak)) const EC_METHOD *EC_GFp_mont_method(void) { return NULL; }
__attribute__((weak)) const EC_METHOD *EC_GFp_nist_method(void) { return NULL; }
#endif

/* ── BoringSSL compat: SSL_CTX_set_security_level (no-op) ───────── */
void SSL_CTX_set_security_level(void *ctx, int level) {
  (void)ctx; (void)level;
}

/* ── BoringSSL compat: SSL_CIPHER_find ──────────────────────────── */
#include <openssl/ssl.h>
const void *SSL_CIPHER_find(const void *ssl, const unsigned char *ptr) {
  (void)ssl;
  uint16_t id = (((uint16_t)ptr[0]) << 8) | ptr[1];
  return SSL_get_cipher_by_value(id);
}

/* ── BoringSSL compat: functions not in BoringSSL ───────────────── */
void *SSL_get_client_ciphers(const void *ssl) { (void)ssl; return NULL; }
void SSL_set_session_secret_cb(void *ssl, void *cb, void *arg) {
  (void)ssl; (void)cb; (void)arg;
}

/* ── curve25519-donna basepoint multiply ────────────────────────── */
extern int curve25519_donna(unsigned char *output, const unsigned char *secret,
                             const unsigned char *bp);
static const unsigned char basepoint[32] = {9};
int curved25519_scalarmult_basepoint_donna(unsigned char *output,
                                            const unsigned char *secret) {
  return curve25519_donna(output, secret, basepoint);
}

/* ── libevent: evutil_secure_rng_add_bytes ──────────────────────── */
/* Only stub on platforms where libevent doesn't export it */
#if !defined(_WIN32)
void evutil_secure_rng_add_bytes(const char *dat, size_t datlen) {
  (void)dat; (void)datlen;
}
#endif

/* ── explicit_bzero (weak, in case platform doesn't provide it) ── */
__attribute__((weak))
void explicit_bzero(void *s, size_t n) {
  volatile unsigned char *p = (volatile unsigned char *)s;
  while (n--) *p++ = 0;
}
