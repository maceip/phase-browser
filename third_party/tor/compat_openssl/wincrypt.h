/* Shim wincrypt.h — includes the real wincrypt.h then undefs X509_NAME
   to prevent collision with BoringSSL's typedef. */
#include_next <wincrypt.h>

#ifdef X509_NAME
#undef X509_NAME
#endif
