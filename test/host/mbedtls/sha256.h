#pragma once
// Stand-in for the ESP32's mbedTLS header, backed by OpenSSL on the PC.
#include <openssl/sha.h>
static inline int mbedtls_sha256_ret(const unsigned char* in, size_t len,
                                     unsigned char out[32], int is224) {
    (void)is224;
    return SHA256(in, len, out) ? 0 : -1;
}
