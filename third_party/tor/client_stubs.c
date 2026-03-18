/* client_stubs.c — Stub implementations for relay/server-only functions.
   Used when building Tor as a client-only (no relay/dirauth modules). */

#include <stddef.h>
#include <stdint.h>

/* Relay/router stubs */
void router_reset_warnings(void) {}
int server_mode(const void *options) { (void)options; return 0; }
void dump_dns_mem_usage(int severity) { (void)severity; }
int authdir_mode(const void *options) { (void)options; return 0; }
int dirserv_load_fingerprint_file(void) { return 0; }
int load_ed_keys(const void *options, long now) { (void)options; (void)now; return 0; }
int generate_ed_link_cert(const void *options, long now, int force) {
  (void)options; (void)now; (void)force; return 0;
}
void dns_reset(void) {}
int should_refuse_unknown_exits(const void *options) { (void)options; return 0; }
int router_initialize_tls_context(void) { return 0; }
int router_compare_to_my_exit_policy(const void *conn) { (void)conn; return -1; }
uint16_t routerconf_find_or_port(const void *options, int family) {
  (void)options; (void)family; return 0;
}
const void *router_get_active_listener_port_by_type_af(int type, int family) {
  (void)type; (void)family; return NULL;
}
uint16_t routerconf_find_dir_port(const void *options, uint16_t dirport) {
  (void)options; (void)dirport; return 0;
}
void mark_my_descriptor_dirty(const char *reason) { (void)reason; }
int client_identity_key_is_set(void) { return 0; }
int init_keys(void) { return 0; }
int init_keys_client(void) { return 0; }
const void *router_get_my_routerinfo(void) { return NULL; }
void relay_address_new_suggestion(const void *addr, const void *d_conn, int src) {
  (void)addr; (void)d_conn; (void)src;
}
int onion_pending_remove(void *circ) { (void)circ; return 0; }
const void *get_tlsclient_identity_key(void) { return NULL; }

/* Compression stubs (lzma/zstd disabled) */
size_t tor_lzma_get_total_allocation(void) { return 0; }
size_t tor_zstd_get_total_allocation(void) { return 0; }

/* Windows-only stub */
#if !defined(_WIN32)
struct subsys_fns_t;
/* Provide a NULL-like symbol that the linker can find */
const void *sys_winprocess = NULL;
#endif

/* readpassphrase stub (not available on Android) */
char *readpassphrase(const char *prompt, char *buf, size_t bufsiz, int flags) {
  (void)prompt; (void)flags;
  if (buf && bufsiz > 0) buf[0] = '\0';
  return buf;
}

/* BoringSSL: SSL_CIPHER_find stub */
#include <openssl/ssl.h>
#ifndef HAVE_SSL_CIPHER_FIND
const void *SSL_CIPHER_find(const void *ssl, const unsigned char *ptr) {
  (void)ssl;
  uint16_t id = (((uint16_t)ptr[0]) << 8) | ptr[1];
  return SSL_get_cipher_by_value(id);
}
#endif

/* Additional relay stub */
int router_digest_is_me(const char *digest) { (void)digest; return 0; }

/* LZMA stubs (disabled) */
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

/* ZSTD stubs (disabled) */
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

/* BoringSSL: SSL_get_client_ciphers stub */
void *SSL_get_client_ciphers(const void *ssl) { (void)ssl; return NULL; }

/* BoringSSL: SSL_set_session_secret_cb stub (no-op for client) */
void SSL_set_session_secret_cb(void *ssl, void *cb, void *arg) {
  (void)ssl; (void)cb; (void)arg;
}

/* curve25519-donna basepoint multiply */
#include <string.h>
extern int curve25519_donna(unsigned char *output, const unsigned char *secret,
                             const unsigned char *bp);
static const unsigned char basepoint[32] = {9};
int curved25519_scalarmult_basepoint_donna(unsigned char *output,
                                            const unsigned char *secret) {
  return curve25519_donna(output, secret, basepoint);
}

/* Additional relay/router stubs (client-only build) */
int router_is_me(const void *ri) { (void)ri; return 0; }
int router_extrainfo_digest_is_me(const char *digest) { (void)digest; return 0; }
const void *router_get_my_routerinfo_with_err(int *err) { if(err) *err=0; return NULL; }
const void *router_get_my_extrainfo(void) { return NULL; }
int router_get_rsa_onion_pkey(const char *pkey, size_t len, void *out, size_t outlen) {
  (void)pkey; (void)len; (void)out; (void)outlen; return -1;
}
const char *router_get_descriptor_gen_reason(void) { return ""; }
int router_my_exit_policy_is_reject_star(void) { return 1; }
int router_new_consensus_params(const void *ns) { (void)ns; return 0; }
int routerinfo_err_is_transient(int err) { (void)err; return 0; }
const char *routerinfo_err_to_string(int err) { (void)err; return "unknown"; }
int server_identity_key_is_set(void) { return 0; }
void relay_find_addr_to_publish(const void *options, int family,
                                int method, void *addr_out) {
  (void)options; (void)family; (void)method; (void)addr_out;
}
void onion_consensus_has_changed(const void *ns) { (void)ns; }
void ntor_key_map_free_(void *map) { (void)map; }

/* LZMA/ZSTD init stubs */
void tor_lzma_init(void) {}
void tor_zstd_init(void) {}
void tor_zstd_warn_if_version_mismatched(void) {}

/* Router exit policy stub */
const char *router_dump_exit_policy_to_string(const void *ri, int include_ipv4,
                                               int include_ipv6) {
  (void)ri; (void)include_ipv4; (void)include_ipv6; return "";
}

/* libevent: evutil_secure_rng_add_bytes (not in all libevent builds) */
void evutil_secure_rng_add_bytes(const char *dat, size_t datlen) {
  (void)dat; (void)datlen;
}

/* explicit_bzero — may be missing depending on API level / compilation mode */
__attribute__((weak))
void explicit_bzero(void *s, size_t n) {
  volatile unsigned char *p = (volatile unsigned char *)s;
  while (n--) *p++ = 0;
}
