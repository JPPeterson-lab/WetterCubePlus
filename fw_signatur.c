// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Jan Althaus (JPPeterson-lab)
// Pruefung signierter Firmware, siehe fw_signatur.h
#include "fw_signatur.h"
#include <string.h>
#include "mbedtls/pk.h"

// Oeffentlicher Schluessel (ECDSA P-256). Der private liegt nur beim Herausgeber (~/.wettercube-signatur/, nie im Git).
static const char FW_SIG_SCHLUESSEL[] =
    "-----BEGIN PUBLIC KEY-----\n"
    "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAE3nkTSdXkQpBRjGDi2wZuvI7pMzbw\n"
    "q3/05zxODD6XaUUe/cH4/VMjgVzQJctj9ET4/Fgj2+PYMifVJ/xgW5FSRw==\n"
    "-----END PUBLIC KEY-----\n";

static const uint8_t MAGIC[8] = {'W', 'C', 'S', 'I', 'G', '1', 0, 0};

void fw_sig_start(fw_sig_t* s) {
  memset(s, 0, sizeof(*s));
  mbedtls_sha256_init(&s->sha);
  mbedtls_sha256_starts(&s->sha, 0);
  s->aktiv = 1;
}

// Haelt immer die letzten 128 Bytes zurueck; alles davor geht in den Hash.
void fw_sig_daten(fw_sig_t* s, const uint8_t* d, size_t n) {
  if (!s->aktiv || n == 0) return;
  s->gesamt += n;
  size_t summe = s->restLen + n;
  if (summe <= FW_SIG_ANHANG) {
    memcpy(s->rest + s->restLen, d, n);
    s->restLen = summe;
    return;
  }
  size_t zuHashen = summe - FW_SIG_ANHANG;              // so viele der aeltesten Bytes sind sicher kein Anhang
  size_t ausRest = zuHashen < s->restLen ? zuHashen : s->restLen;
  if (ausRest) mbedtls_sha256_update(&s->sha, s->rest, ausRest);
  size_t ausNeu = zuHashen - ausRest;
  if (ausNeu) mbedtls_sha256_update(&s->sha, d, ausNeu);
  // neuer Rest: was vom alten Rest uebrig ist, dann der Rest der neuen Daten
  size_t restAlt = s->restLen - ausRest;
  if (restAlt && ausRest) memmove(s->rest, s->rest + ausRest, restAlt);
  memcpy(s->rest + restAlt, d + ausNeu, n - ausNeu);
  s->restLen = restAlt + (n - ausNeu);                   // = FW_SIG_ANHANG
}

void fw_sig_ende(fw_sig_t* s) {
  if (s->aktiv) mbedtls_sha256_free(&s->sha);
  s->aktiv = 0;
}

int fw_sig_pruefen(fw_sig_t* s) {
  if (!s->aktiv) return FW_SIG_INTERN;
  int code = FW_SIG_KEIN_ANHANG;
  if (s->restLen == FW_SIG_ANHANG && memcmp(s->rest, MAGIC, sizeof(MAGIC)) == 0) {
    size_t sigLen = (size_t)s->rest[8] | ((size_t)s->rest[9] << 8);
    if (sigLen < 8 || sigLen > FW_SIG_ANHANG - 10) {
      code = FW_SIG_FALSCH;
    } else {
      uint8_t hash[32];
      mbedtls_sha256_finish(&s->sha, hash);
      mbedtls_pk_context pk;
      mbedtls_pk_init(&pk);
      if (mbedtls_pk_parse_public_key(&pk, (const unsigned char*)FW_SIG_SCHLUESSEL, sizeof(FW_SIG_SCHLUESSEL)) != 0) {
        code = FW_SIG_INTERN;
      } else {
        code = mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, hash, sizeof(hash), s->rest + 10, sigLen) == 0 ? FW_SIG_OK : FW_SIG_FALSCH;
      }
      mbedtls_pk_free(&pk);
    }
  }
  fw_sig_ende(s);
  return code;
}

const char* fw_sig_text(int code) {
  switch (code) {
    case FW_SIG_OK: return "Signatur in Ordnung";
    case FW_SIG_KEIN_ANHANG: return "Die Firmware ist nicht signiert und wird nicht installiert";
    case FW_SIG_FALSCH: return "Die Signatur der Firmware stimmt nicht, sie wird nicht installiert";
    default: return "Die Signatur der Firmware lässt sich nicht prüfen";
  }
}
