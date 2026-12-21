#pragma once
#include <stdint.h>

/* API 2.19, WIFI_HOTSPOT. One local WPA2 client, no upstream network.
 * start serves one self-contained HTML resource from the current package at /.
 * It returns 0 and fills these session-only connection details on success.
 * Display the password locally; a new start generates fresh credentials. */
#define X622_HOTSPOT_PAGE_MAX 8192u
#define X622_HOTSPOT_BODY_MAX 1024u
#define X622_HOTSPOT_GET 1u
#define X622_HOTSPOT_POST 2u

/* API 2.20. Pass this flag to hotspot_start_ex for AP-only DNS and
 * phone portal detection. Only the local IPv4 origin serves the page
 * and /api. The phone may require tapping a notification or scanning
 * the page URL. Zero flags keep the original manual-only behavior. */
#define X622_HOTSPOT_PORTAL 1u
/* Opt in to a fresh eight-digit WPA2 password. The default stays at
 * twelve alphanumeric characters. Treat the digits as a string. */
#define X622_HOTSPOT_NUMERIC_PIN 2u
/* Count only an associated phone assigned IPv4 by this session's DHCP
 * server. Leave the join QR visible while authentication/DHCP is pending. */
#define X622_HOTSPOT_WAIT_FOR_IP 4u

typedef struct {
    char ssid[33], password[13];
    uint8_t ipv4[4], reserved[2];
} x622_hotspot_info_t;

/* GET /api or POST /api (Content-Type: application/octet-stream).
 * receive returns 0 if idle or the 12-byte header plus actual body bytes.
 * A short buffer leaves the request pending. Reply once with the matching id
 * within 3 s, using status 200, 400, 409, 500 or 503. Reply bodies are binary.
 * A timed-out HTTP request may already have been applied; design writes so a
 * retry can safely reconcile with GET. No WASM buffer is retained by the host. */
typedef struct {
    uint32_t id, method, body_bytes;
    uint8_t body[X622_HOTSPOT_BODY_MAX];
} x622_hotspot_request_t;
