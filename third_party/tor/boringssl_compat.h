/* boringssl_compat.h — Shim for building Tor's TLS code against BoringSSL.
 *
 * BoringSSL is largely OpenSSL 1.1-compatible but removes DHE cipher suites,
 * some TLS text constants, and a few APIs that Tor's server-side code uses.
 *
 * Since we embed Tor as a CLIENT only (not a relay), server-side code paths
 * are dead code.  This header provides stubs so everything compiles.
 */

#ifndef TOR_BORINGSSL_COMPAT_H_
#define TOR_BORINGSSL_COMPAT_H_

#include <openssl/base.h>

#if defined(OPENSSL_IS_BORINGSSL)

#include <openssl/ssl.h>

/* =========================================================================
 * 1. DHE cipher text string constants
 *
 * BoringSSL removed all DHE cipher suites.  Tor's server cipher lists
 * reference these unconditionally.  We define them as string literals so
 * the code compiles; SSL_CTX_set_cipher_list() will simply ignore any
 * cipher it doesn't recognize, so these are harmless at runtime.
 * ========================================================================= */

#ifndef TLS1_TXT_DHE_RSA_WITH_AES_256_SHA
#define TLS1_TXT_DHE_RSA_WITH_AES_256_SHA          "DHE-RSA-AES256-SHA"
#endif
#ifndef TLS1_TXT_DHE_RSA_WITH_AES_128_SHA
#define TLS1_TXT_DHE_RSA_WITH_AES_128_SHA          "DHE-RSA-AES128-SHA"
#endif
#ifndef TLS1_TXT_DHE_RSA_WITH_AES_256_GCM_SHA384
#define TLS1_TXT_DHE_RSA_WITH_AES_256_GCM_SHA384   "DHE-RSA-AES256-GCM-SHA384"
#endif
#ifndef TLS1_TXT_DHE_RSA_WITH_AES_128_GCM_SHA256
#define TLS1_TXT_DHE_RSA_WITH_AES_128_GCM_SHA256   "DHE-RSA-AES128-GCM-SHA256"
#endif
#ifndef TLS1_TXT_DHE_RSA_WITH_AES_256_CCM
#define TLS1_TXT_DHE_RSA_WITH_AES_256_CCM           "DHE-RSA-AES256-CCM"
#endif
#ifndef TLS1_TXT_DHE_RSA_WITH_AES_128_CCM
#define TLS1_TXT_DHE_RSA_WITH_AES_128_CCM           "DHE-RSA-AES128-CCM"
#endif
#ifndef TLS1_TXT_DHE_RSA_WITH_AES_256_SHA256
#define TLS1_TXT_DHE_RSA_WITH_AES_256_SHA256        "DHE-RSA-AES256-SHA256"
#endif
#ifndef TLS1_TXT_DHE_RSA_WITH_AES_128_SHA256
#define TLS1_TXT_DHE_RSA_WITH_AES_128_SHA256        "DHE-RSA-AES128-SHA256"
#endif
#ifndef TLS1_TXT_DHE_RSA_WITH_CHACHA20_POLY1305
#define TLS1_TXT_DHE_RSA_WITH_CHACHA20_POLY1305     "DHE-RSA-CHACHA20-POLY1305"
#endif

/* SSL3-era DHE/DES ciphers */
#ifndef SSL3_TXT_EDH_RSA_DES_192_CBC3_SHA
#define SSL3_TXT_EDH_RSA_DES_192_CBC3_SHA           "EDH-RSA-DES-CBC3-SHA"
#endif
#ifndef SSL3_TXT_RSA_DES_192_CBC3_SHA
#define SSL3_TXT_RSA_DES_192_CBC3_SHA               "DES-CBC3-SHA"
#endif

/* RSA key-transport ciphers (BoringSSL may not define the text macros) */
#ifndef TLS1_TXT_RSA_WITH_AES_128_SHA
#define TLS1_TXT_RSA_WITH_AES_128_SHA               "AES128-SHA"
#endif
#ifndef TLS1_TXT_RSA_WITH_AES_256_SHA
#define TLS1_TXT_RSA_WITH_AES_256_SHA               "AES256-SHA"
#endif

/* TLS 1.3 cipher text macros */
#ifndef TLS1_3_TXT_AES_128_GCM_SHA256
#define TLS1_3_TXT_AES_128_GCM_SHA256               "TLS_AES_128_GCM_SHA256"
#endif
#ifndef TLS1_3_TXT_AES_256_GCM_SHA384
#define TLS1_3_TXT_AES_256_GCM_SHA384               "TLS_AES_256_GCM_SHA384"
#endif
#ifndef TLS1_3_TXT_CHACHA20_POLY1305_SHA256
#define TLS1_3_TXT_CHACHA20_POLY1305_SHA256          "TLS_CHACHA20_POLY1305_SHA256"
#endif
#ifndef TLS1_3_TXT_AES_128_CCM_SHA256
#define TLS1_3_TXT_AES_128_CCM_SHA256                "TLS_AES_128_CCM_SHA256"
#endif

/* =========================================================================
 * 2. Handshake state types and macros
 *
 * BoringSSL doesn't expose OSSL_HANDSHAKE_STATE or TLS_ST_* constants.
 * SSL_get_state() returns an int.  We're client-only so the server hello
 * check is never meaningful — just make it always false.
 * ========================================================================= */

/* Override Tor's compat_openssl.h definitions for BoringSSL */
#ifdef OSSL_HANDSHAKE_STATE
#undef OSSL_HANDSHAKE_STATE
#endif
#define OSSL_HANDSHAKE_STATE int

#ifdef STATE_IS_SW_SERVER_HELLO
#undef STATE_IS_SW_SERVER_HELLO
#endif
#define STATE_IS_SW_SERVER_HELLO(st) (0) /* client-only: never true */

#ifdef CONST_IF_OPENSSL_1_1_API
#undef CONST_IF_OPENSSL_1_1_API
#endif
#define CONST_IF_OPENSSL_1_1_API const

/* =========================================================================
 * 3. SSL_set_session_secret_cb — server-side only, doesn't exist in BoringSSL
 *
 * Used by Tor relays for cipher negotiation.  No-op for client-only builds.
 * ========================================================================= */

#ifndef SSL_set_session_secret_cb
#define SSL_set_session_secret_cb(ssl, cb, arg) ((void)0)
#endif

/* =========================================================================
 * 4. SSL_CIPHER_find — missing in BoringSSL
 *
 * Used to check if a cipher ID is supported.  BoringSSL's
 * SSL_get_cipher_by_value() serves the same purpose.
 * ========================================================================= */

#ifndef HAVE_SSL_CIPHER_FIND
/* If SSL_CIPHER_find isn't declared, provide a wrapper.  BoringSSL has
 * SSL_get_cipher_by_value() which takes a uint16_t cipher suite value. */
static inline const SSL_CIPHER *
SSL_CIPHER_find(const SSL *ssl, const unsigned char *ptr) {
  (void)ssl;
  uint16_t id = (((uint16_t)ptr[0]) << 8) | ptr[1];
  return SSL_get_cipher_by_value(id);
}
#define HAVE_SSL_CIPHER_FIND 1
#endif

/* =========================================================================
 * 5. EC_GFp_*_method — missing in BoringSSL
 *
 * Used only for a log warning about ECDH acceleration.  Stub them out.
 * ========================================================================= */

#include <openssl/ec.h>

#ifndef EC_GFp_simple_method
static inline const EC_METHOD *EC_GFp_simple_method(void) { return NULL; }
#endif
#ifndef EC_GFp_mont_method
static inline const EC_METHOD *EC_GFp_mont_method(void) { return NULL; }
#endif
#ifndef EC_GFp_nist_method
static inline const EC_METHOD *EC_GFp_nist_method(void) { return NULL; }
#endif

/* =========================================================================
 * 6. DH support
 *
 * BoringSSL has DH objects but doesn't support DHE in TLS.
 * Tor's crypto_dh_new_openssl_tls() creates a DH for the TLS context.
 * SSL_CTX_set_tmp_dh() exists in BoringSSL (no-ops effectively since
 * DHE ciphers aren't negotiated), so no shim needed there.
 * ========================================================================= */

/* No shim needed — DH_new/DH_free/SSL_CTX_set_tmp_dh exist in BoringSSL */

/* =========================================================================
 * 7. Renegotiation flag — internal SSL3 struct access
 *
 * tor_tls_block_renegotiation() tries to access ssl->s3->flags.
 * BoringSSL doesn't expose this.  Define away the flag so the #ifdef
 * in tortls_openssl.c skips that code path.
 * ========================================================================= */

#ifdef SUPPORT_UNSAFE_RENEGOTIATION_FLAG
#undef SUPPORT_UNSAFE_RENEGOTIATION_FLAG
#endif
/* Not defined = code path skipped */

/* =========================================================================
 * 8. SSL_R_RECORD_TOO_LARGE
 *
 * BoringSSL has this — no shim needed.  But guard just in case.
 * ========================================================================= */

#ifndef SSL_R_RECORD_TOO_LARGE
#define SSL_R_RECORD_TOO_LARGE 0xfffe  /* dummy, never matched */
#endif

/* =========================================================================
 * 9. SSL_OP_NO_SESSION_RESUMPTION_ON_RENEGOTIATION — may be missing
 * ========================================================================= */

#ifndef SSL_OP_NO_SESSION_RESUMPTION_ON_RENEGOTIATION
#define SSL_OP_NO_SESSION_RESUMPTION_ON_RENEGOTIATION 0
#endif

/* =========================================================================
 * 10. SSL_MODE_RELEASE_BUFFERS — may be missing
 * ========================================================================= */

#ifndef SSL_MODE_RELEASE_BUFFERS
#define SSL_MODE_RELEASE_BUFFERS 0
#endif

/* =========================================================================
 * 11. SSL_OP_TLSEXT_PADDING — may be missing
 * ========================================================================= */

#ifndef SSL_OP_TLSEXT_PADDING
#define SSL_OP_TLSEXT_PADDING 0
#endif

#endif /* OPENSSL_IS_BORINGSSL */

#endif /* TOR_BORINGSSL_COMPAT_H_ */
