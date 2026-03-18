/* config_openssl.h — auto-included before Tor's OpenSSL-using code.
   Provides BoringSSL compatibility definitions. */
#ifndef TOR_CONFIG_OPENSSL_H_
#define TOR_CONFIG_OPENSSL_H_

#if defined(OPENSSL_IS_BORINGSSL)
#include "boringssl_compat.h"
#endif

#endif
