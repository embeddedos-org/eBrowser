// SPDX-License-Identifier: MIT
// TLS module tests for eBrowser web browser
#include "eBrowser/tls.h"
#include <stdio.h>
#include <string.h>
#if defined(EB_USE_MBEDTLS) && !defined(_WIN32)
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

static int s_pass = 0, s_fail = 0;
#define TEST(name) static void name(void)
#define RUN(name) do { printf("  %s... ", #name); name(); printf("PASS\n"); s_pass++; } while(0)
#define ASSERT(cond) do { if(!(cond)) { printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); s_fail++; return; } } while(0)

TEST(test_config_default) {
    eb_tls_config_t cfg = eb_tls_config_default();
    /* A default config must refuse anything below TLS 1.2 and must verify
     * both the peer chain and the hostname; a default that silently skips
     * verification is the failure mode this asserts against. */
    ASSERT(cfg.min_version == EB_TLS_1_2);
    ASSERT(cfg.max_version == EB_TLS_1_3);
    ASSERT(cfg.verify_peer == true);
    ASSERT(cfg.verify_hostname == true);
    ASSERT(cfg.ca_cert_path == NULL);
    ASSERT(cfg.cipher_count == 3);
    ASSERT(cfg.preferred_ciphers[0] == EB_CIPHER_AES_128_GCM_SHA256);
    ASSERT(cfg.preferred_ciphers[1] == EB_CIPHER_AES_256_GCM_SHA384);
    ASSERT(cfg.preferred_ciphers[2] == EB_CIPHER_AES_128_CBC_SHA256);
}

TEST(test_tls_init) {
    eb_tls_ctx_t ctx;
    ASSERT(eb_tls_init(&ctx, NULL) == 0);
    ASSERT(ctx.state == EB_TLS_STATE_IDLE);
    ASSERT(ctx.verify_peer == true);
    eb_tls_free(&ctx);
}

TEST(test_tls_init_with_config) {
    eb_tls_config_t cfg = eb_tls_config_default();
    cfg.verify_peer = false;
    eb_tls_ctx_t ctx;
    ASSERT(eb_tls_init(&ctx, &cfg) == 0);
    ASSERT(ctx.verify_peer == false);
    eb_tls_free(&ctx);
}

TEST(test_tls_set_hostname) {
    eb_tls_ctx_t ctx;
    eb_tls_init(&ctx, NULL);
    ASSERT(eb_tls_set_hostname(&ctx, "example.com") == 0);
    ASSERT(strcmp(ctx.hostname, "example.com") == 0);
    eb_tls_free(&ctx);
}

TEST(test_session_cache_full) {
    eb_tls_session_t s = {0}, out;
    char host[32];
    s.valid = true;
    for (int i = 0; i < 16; i++) {
        snprintf(host, sizeof(host), "full%d.com", i);
        eb_tls_session_invalidate(host);
        strcpy(s.hostname, host);
        eb_tls_session_save(&s);
    }
    strcpy(s.hostname, "full0.com");
    s.master_secret[0] = 7;
    ASSERT(eb_tls_session_save(&s) == 0);
    ASSERT(eb_tls_session_load("full0.com", &out) == 0);
    ASSERT(out.master_secret[0] == 7);
    strcpy(s.hostname, "another.com");
    ASSERT(eb_tls_session_save(&s) == -1);
    eb_tls_session_invalidate("full1.com");
    ASSERT(eb_tls_session_save(&s) == 0);
    ASSERT(eb_tls_session_load("another.com", &out) == 0);
    for (int i = 0; i < 16; i++) {
        snprintf(host, sizeof(host), "full%d.com", i);
        eb_tls_session_invalidate(host);
    }
    eb_tls_session_invalidate("another.com");
}

TEST(test_tls_handshake) {
    eb_tls_ctx_t ctx;
    eb_tls_init(&ctx, NULL);
#ifndef EB_USE_MBEDTLS
    /* Stub handshake works with invalid socket */
    ASSERT(eb_tls_handshake(&ctx, -1) == 0);
    ASSERT(ctx.state == EB_TLS_STATE_ESTABLISHED);
    ASSERT(ctx.session.valid == true);
#else
    /* With real mbedTLS, handshake needs a real socket — just test init state */
    ASSERT(ctx.state == EB_TLS_STATE_IDLE);
#endif
    eb_tls_free(&ctx);
}

TEST(test_tls_close) {
    eb_tls_ctx_t ctx;
    eb_tls_init(&ctx, NULL);
#ifndef EB_USE_MBEDTLS
    eb_tls_handshake(&ctx, -1);
    eb_tls_close(&ctx);
    ASSERT(ctx.state == EB_TLS_STATE_CLOSED);
#else
    eb_tls_close(&ctx);
    ASSERT(ctx.state == EB_TLS_STATE_CLOSED);
#endif
    eb_tls_free(&ctx);
}

TEST(test_tls_free) {
    eb_tls_ctx_t ctx;
    eb_tls_init(&ctx, NULL);
    eb_tls_free(&ctx);
    ASSERT(ctx.state == 0);
}

TEST(test_cert_hostname_exact) {
    ASSERT(eb_cert_hostname_match("example.com", "example.com") == true);
    ASSERT(eb_cert_hostname_match("example.com", "other.com") == false);
}

TEST(test_cert_hostname_wildcard) {
    ASSERT(eb_cert_hostname_match("*.example.com", "www.example.com") == true);
    ASSERT(eb_cert_hostname_match("*.example.com", "api.example.com") == true);
    ASSERT(eb_cert_hostname_match("*.example.com", "example.com") == false);
}

TEST(test_cert_hostname_null) {
    ASSERT(eb_cert_hostname_match(NULL, "test.com") == false);
    ASSERT(eb_cert_hostname_match("test.com", NULL) == false);
}

TEST(test_cert_check_expiry) {
    eb_certificate_t cert = {0};
    cert.not_before = 1000;
    cert.not_after = 2000;
    ASSERT(eb_cert_check_expiry(&cert, 1500) == EB_CERT_OK);
    ASSERT(eb_cert_check_expiry(&cert, 500) == EB_CERT_NOT_YET_VALID);
    ASSERT(eb_cert_check_expiry(&cert, 3000) == EB_CERT_EXPIRED);
}

TEST(test_cert_validate_empty_chain) {
    eb_cert_chain_t chain = {0};
    ASSERT(eb_cert_validate_chain(&chain, "test.com") == EB_CERT_UNTRUSTED_CA);
}

TEST(test_cert_validate_hostname_mismatch) {
    eb_cert_chain_t chain = {0};
    chain.cert_count = 2;
    strncpy(chain.certs[0].common_name, "other.com", 255);
    chain.certs[1].is_ca = true;
    ASSERT(eb_cert_validate_chain(&chain, "example.com") == EB_CERT_HOSTNAME_MISMATCH);
}

TEST(test_cert_validate_self_signed) {
    eb_cert_chain_t chain = {0};
    chain.cert_count = 1;
    strncpy(chain.certs[0].common_name, "example.com", 255);
    ASSERT(eb_cert_validate_chain(&chain, "example.com") == EB_CERT_SELF_SIGNED);
}

TEST(test_cert_status_strings) {
    ASSERT(strcmp(eb_cert_status_string(EB_CERT_OK), "Certificate valid") == 0);
    ASSERT(strcmp(eb_cert_status_string(EB_CERT_EXPIRED), "Certificate expired") == 0);
    ASSERT(strcmp(eb_cert_status_string(EB_CERT_HOSTNAME_MISMATCH), "Hostname mismatch") == 0);
    ASSERT(strcmp(eb_cert_status_string(EB_CERT_SELF_SIGNED), "Self-signed certificate") == 0);
}

TEST(test_session_save_load) {
    eb_tls_session_t session = {0};
    strncpy(session.hostname, "test.com", EB_TLS_MAX_HOSTNAME - 1);
    session.valid = true;
    session.master_secret[0] = 42;
    ASSERT(eb_tls_session_save(&session) == 0);
    eb_tls_session_t loaded;
    ASSERT(eb_tls_session_load("test.com", &loaded) == 0);
    ASSERT(loaded.master_secret[0] == 42);
}

TEST(test_session_invalidate) {
    eb_tls_session_t session = {0};
    strncpy(session.hostname, "invalidate.com", EB_TLS_MAX_HOSTNAME - 1);
    session.valid = true;
    eb_tls_session_save(&session);
    eb_tls_session_invalidate("invalidate.com");
    eb_tls_session_t loaded;
    ASSERT(eb_tls_session_load("invalidate.com", &loaded) != 0);
}

TEST(test_tls_init_free_lifecycle) {
    eb_tls_ctx_t ctx;
    eb_tls_config_t cfg = eb_tls_config_default();
    ASSERT(eb_tls_init(&ctx, &cfg) == 0);
    ASSERT(ctx.state == EB_TLS_STATE_IDLE);
    eb_tls_free(&ctx);
    /* After free, ctx should be zeroed */
    ASSERT(ctx.state == 0);
}

TEST(test_tls_init_default_config) {
    eb_tls_ctx_t ctx;
    ASSERT(eb_tls_init(&ctx, NULL) == 0);
    ASSERT(ctx.verify_peer == true);
    ASSERT(ctx.verify_hostname == true);
    eb_tls_free(&ctx);
}

TEST(test_tls_init_custom_config) {
    eb_tls_config_t cfg = eb_tls_config_default();
    cfg.verify_peer = false;
    cfg.verify_hostname = false;
    eb_tls_ctx_t ctx;
    ASSERT(eb_tls_init(&ctx, &cfg) == 0);
    ASSERT(ctx.verify_peer == false);
    ASSERT(ctx.verify_hostname == false);
    eb_tls_free(&ctx);
}

TEST(test_tls_init_close_free) {
    eb_tls_ctx_t ctx;
    ASSERT(eb_tls_init(&ctx, NULL) == 0);
    eb_tls_close(&ctx);
    ASSERT(ctx.state == EB_TLS_STATE_CLOSED);
    eb_tls_free(&ctx);
    ASSERT(ctx.state == 0);
}

TEST(test_tls_set_hostname_after_init) {
    eb_tls_ctx_t ctx;
    ASSERT(eb_tls_init(&ctx, NULL) == 0);
    ASSERT(eb_tls_set_hostname(&ctx, "secure.example.com") == 0);
    ASSERT(strcmp(ctx.hostname, "secure.example.com") == 0);
    ASSERT(strcmp(ctx.session.hostname, "secure.example.com") == 0);
    eb_tls_free(&ctx);
}

#if defined(EB_USE_MBEDTLS) && !defined(_WIN32)
/* mbedTLS 3.x does its TLS 1.3 key exchange through PSA Crypto, which must
 * be initialised with psa_crypto_init() before the first handshake. Without
 * it the client fails while building its ClientHello and nothing reaches
 * the wire, so every HTTPS request fails. The peer here never answers (its
 * write side is shut, so the client sees EOF instead of blocking): the
 * handshake fails either way, but a ClientHello record must have been sent. */
TEST(test_tls_handshake_sends_client_hello) {
    int sv[2];
    ASSERT(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
    shutdown(sv[1], SHUT_WR);

    eb_tls_ctx_t ctx;
    int init_rc = eb_tls_init(&ctx, NULL);
    int host_rc = eb_tls_set_hostname(&ctx, "localhost");
    int hs_rc = eb_tls_handshake(&ctx, sv[0]);
    eb_tls_free(&ctx);                     /* closes sv[0] */

    unsigned char rec[5] = {0};
    fcntl(sv[1], F_SETFL, O_NONBLOCK);
    ssize_t n = recv(sv[1], rec, sizeof(rec), 0);
    close(sv[1]);

    ASSERT(init_rc == 0);
    ASSERT(host_rc == 0);
    ASSERT(hs_rc != 0);                    /* the peer sent nothing back */
    ASSERT(n == (ssize_t)sizeof(rec));     /* a TLS record was written */
    ASSERT(rec[0] == 0x16);                /* content type: handshake */
    ASSERT(rec[1] == 0x03);                /* record version 3.x */
}
#endif

int main(void) {
    printf("=== TLS Tests ===\n");
    RUN(test_config_default); RUN(test_tls_init); RUN(test_tls_init_with_config);
    RUN(test_tls_set_hostname); RUN(test_tls_handshake); RUN(test_tls_close); RUN(test_tls_free);
    RUN(test_session_cache_full);
    RUN(test_cert_hostname_exact); RUN(test_cert_hostname_wildcard); RUN(test_cert_hostname_null);
    RUN(test_cert_check_expiry); RUN(test_cert_validate_empty_chain);
    RUN(test_cert_validate_hostname_mismatch); RUN(test_cert_validate_self_signed);
    RUN(test_cert_status_strings); RUN(test_session_save_load); RUN(test_session_invalidate);
    /* mbedTLS lifecycle tests */
    RUN(test_tls_init_free_lifecycle); RUN(test_tls_init_default_config);
    RUN(test_tls_init_custom_config); RUN(test_tls_init_close_free);
    RUN(test_tls_set_hostname_after_init);
#if defined(EB_USE_MBEDTLS) && !defined(_WIN32)
    RUN(test_tls_handshake_sends_client_hello);
#endif
    printf("\nResults: %d passed, %d failed\n", s_pass, s_fail);
    return s_fail > 0 ? 1 : 0;
}
