// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Jan Althaus (JPPeterson-lab)
// Signierte Firmware-Updates: Jede .bin traegt am Ende einen 128-Byte-Anhang mit einer ECDSA-P-256-Signatur ueber SHA-256
// aller Bytes davor (erzeugt von tools/firmware-signieren.py im Website-Repo). Das Geraet rechnet beim Schreiben mit
// (fw_sig_daten) und prueft vor dem Umschalten (fw_sig_pruefen): Fremde oder veraenderte Firmware wird nicht gestartet.
// Der Anhang liegt hinter dem Firmware-Abbild; Bootloader, esp_ota_end und der Web-Installer ignorieren ihn.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "mbedtls/sha256.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FW_SIG_ANHANG 128

typedef struct {
  mbedtls_sha256_context sha;
  uint8_t rest[FW_SIG_ANHANG];   // die jeweils letzten 128 Bytes (noch nicht gehasht: koennten der Anhang sein)
  size_t restLen;
  size_t gesamt;
  int aktiv;
} fw_sig_t;

enum {
  FW_SIG_OK = 0,
  FW_SIG_KEIN_ANHANG = -1,       // unsignierte Datei (alte Version oder eigener Build)
  FW_SIG_FALSCH = -2,            // Signatur passt nicht: veraendert oder mit fremdem Schluessel signiert
  FW_SIG_INTERN = -3,            // Schluessel nicht lesbar o. ae.
};

void fw_sig_start(fw_sig_t* s);
void fw_sig_daten(fw_sig_t* s, const uint8_t* d, size_t n);
int fw_sig_pruefen(fw_sig_t* s);          // gibt danach den Speicher frei; Rueckgabe FW_SIG_*
void fw_sig_ende(fw_sig_t* s);            // bei Abbruch
const char* fw_sig_text(int code);        // deutscher Satz fuer die Anzeige

#ifdef __cplusplus
}
#endif
