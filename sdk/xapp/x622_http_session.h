#pragma once
#include <stdint.h>
/* Optional API 2.17 HTTPS session extension for http_request_headers(). Pass
 * this envelope instead of x622_http_headers_t. Old hosts reject the distinct
 * size. No global cookie jar: only the explicitly named cookie from this
 * application's own verified HTTPS response is returned. The application owns
 * its account data. Attach a stored credential only to its issuing HTTPS
 * origin. No redirects. PollEx: reserved[0] is the captured name=value byte
 * length. Its NUL-terminated bytes follow the response body's NUL. No cookie is
 * returned on transport or non-2xx failure. Capture and send do not require one
 * another. WINDOW reads at most response_limit bytes after skip (<=512 KiB);
 * COMPLETE means EOF was seen, otherwise the next window starts at
 * skip+response_bytes. Release the worker after consuming a response. Never log
 * either cookie field. */
#define X622_HTTP_SESSION_VERSION 1u
#define X622_HTTP_SESSION_WINDOW 1u
typedef struct {
  uint32_t version, size, flags, skip;
  char capture_name[32];
  char cookie[2049];
  uint8_t reserved[3];
} x622_http_session_t;
