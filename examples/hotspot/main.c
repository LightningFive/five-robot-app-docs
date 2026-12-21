#include <stddef.h>
#include "product_input.h"

static product_input_t keys;
static x622_hotspot_info_t hotspot;
static x622_hotspot_request_t request;
static uint8_t switch_value;
static uint64_t next_check_ms;
static int clients;
static int active, stop_pending, ready, exiting;
static x622_gfx_command_t screen[] = {
    {.opcode=X622_GFX_FILL_RECT, .w=240, .h=240, .color=0x0841},
    {.opcode=X622_GFX_TEXT, .flags=X622_GFX_TEXT_CENTER, .x=120, .y=22,
     .color=0xffff, .arg0=2, .text="Local Wi-Fi"},
    {.opcode=X622_GFX_TEXT, .x=16, .y=63, .color=0x07ff, .arg0=2},
    {.opcode=X622_GFX_TEXT, .x=16, .y=89, .color=0xffff, .arg0=2},
    {.opcode=X622_GFX_TEXT, .x=16, .y=115, .color=0xffff, .arg0=2},
    {.opcode=X622_GFX_TEXT, .x=16, .y=150, .color=0xffff, .arg0=2},
    {.opcode=X622_GFX_TEXT, .x=16, .y=191, .color=0x07ff, .arg0=2},
    {.opcode=X622_GFX_TEXT, .x=16, .y=213, .color=0xffff, .arg0=2, .text="Left: exit"}
};

static void label(unsigned row, const char* text) {
    char* out = screen[row].text;
    unsigned i = 0;
    for (; i + 1 < sizeof(screen[row].text) && text[i]; ++i) out[i] = text[i];
    out[i] = '\0';
}

static void address(char out[16]) {
    unsigned pos = 0;
    for (unsigned i = 0; i < 4; ++i) {
        if (i) out[pos++] = '.';
        unsigned digit = hotspot.ipv4[i];
        if (digit >= 100) out[pos++] = (char)('0' + digit / 100);
        if (digit >= 10) out[pos++] = (char)('0' + digit / 10 % 10);
        out[pos++] = (char)('0' + digit % 10);
    }
    out[pos] = '\0';
}

static int draw(const char* error) {
    char ip[16] = {0};
    if (active && !stop_pending) address(ip);
    label(1, active && clients == 1 ? "Phone connected" : "Local Wi-Fi");
    label(2, error ? error : active ? hotspot.ssid : "Hotspot off");
    label(3, active && !stop_pending ? "Wi-Fi password:" : "");
    label(4, active && !stop_pending ? hotspot.password : "");
    label(5, ip);
    label(6, stop_pending ? "Middle: retry stop" : active ? "Middle: stop" : "Middle: start");
    return x622_gfx_submit(screen, sizeof(screen), 0, 0, 240, 240) >= 0;
}

static void serve(void) {
    const int32_t bytes = x622_hotspot_receive(&request, sizeof(request));
    const unsigned header_bytes = offsetof(x622_hotspot_request_t, body);
    if (bytes < (int32_t)header_bytes) return;
    if (request.body_bytes > sizeof(request.body) ||
        (unsigned)bytes != header_bytes + request.body_bytes) {
        (void)x622_hotspot_reply(request.id, 400, &switch_value, 0);
        return;
    }
    if (request.method == X622_HOTSPOT_GET && request.body_bytes == 0) {
        (void)x622_hotspot_reply(request.id, 200, &switch_value, sizeof(switch_value));
    } else if (request.method == X622_HOTSPOT_POST && request.body_bytes == 1 && request.body[0] <= 1) {
        // Store the requested state rather than flipping it, so retries are idempotent.
        switch_value = request.body[0];
        (void)x622_hotspot_reply(request.id, 200, &switch_value, sizeof(switch_value));
    } else {
        (void)x622_hotspot_reply(request.id, 400, &switch_value, 0);
    }
}

void xapp_init(void) {
    product_input_reset(&keys);
    switch_value = 0;
    next_check_ms = 0;
    clients = 0;
    active = stop_pending = exiting = 0;
    ready = draw(NULL);
}

X622_EXPORT("xapp_startup_ready") int32_t xapp_startup_ready(void) {
    return ready && !exiting;
}

void xapp_tick(uint64_t now) {
    if (exiting) return;
    (void)product_input_poll(&keys, now);
    if (!ready || (keys.down & PRODUCT_BACK)) {
        if (x622_exit() >= 0) exiting = 1;
        else (void)draw("Exit unavailable");
        return;
    }
    if (keys.down & PRODUCT_CONFIRM) {
        if (active) {
            stop_pending = x622_hotspot_stop() != 0;
            active = stop_pending;
            (void)draw(stop_pending ? "Stop unconfirmed" : NULL);
        } else {
            static const char page[] = "index.html";
            clients = 0;
            next_check_ms = now;
            active = x622_hotspot_start_ex(page, sizeof(page) - 1, &hotspot, sizeof(hotspot),
                X622_HOTSPOT_PORTAL | X622_HOTSPOT_NUMERIC_PIN | X622_HOTSPOT_WAIT_FOR_IP) == 0;
            (void)draw(active ? NULL : "Check Wi-Fi setup");
        }
    }
    if (active && !stop_pending) {
        serve();
        if (now >= next_check_ms) {
            next_check_ms = now + 250;
            const int count = x622_hotspot_clients();
            if (count != clients) {
                clients = count;
                (void)draw(count < 0 ? "Check connection" : NULL);
            }
        }
    }
}

void xapp_event(uint32_t type, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    (void)type;
    (void)a;
    (void)b;
    (void)c;
    (void)d;
}

void xapp_shutdown(void) {
    if (active) (void)x622_hotspot_stop();
}
