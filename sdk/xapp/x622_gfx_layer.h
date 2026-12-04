#pragma once
#include <stdint.h>

// Optional synchronous gfx_resource extension, version 1. Probe first:
// use any valid background name, one byte X622_LAYER_TAG and rect (-1,-1,0,0).
// Exactly 1 means supported. Older firmware rejects the one-byte request.
// Render with x = -(dirty_x+1), ordinary dirty_y/w/h. Supply this header
// followed by ceil(mask_width*mask_height/2) bytes of row-major high-nibble-
// first A4 coverage. All positions use screen coordinates. A zero-size mask
// or box omits that layer. No pixels or pointers are retained after return.
#define X622_LAYER_TAG 0xA4u
#define X622_LAYER_GLYPHS 0xA5u
#define X622_PANEL_SCROLL 0xA6u
#define X622_SCROLL_BACKDROP 0xA7u
#define X622_SCROLL_FIXED_RAIL 0xA8u
// Successful movement with the exposed portrait and every opaque fill in place.
#define X622_SCROLL_BACKDROP_PAINTED 2
// GLYPHS payload: up to 96 packed {advance, width, height, signed left,
// signed top, A4 pixels} records. The pen starts at mask_x/mask_y.
// Glyphs clip horizontally to the box and vertically to the mask's line
// band. Nonzero coverage from a later glyph replaces earlier coverage.
// Colors are RGB565LE, opacity is 0..15. Radius must fit inside the box.
#pragma pack(push,1)
// X622_SCROLL_BACKDROP uses x=-1, y=signed panel rows (at most 80),
// width=height=0. Payload is the tag plus up to eight disjoint shapes
// at their destination. Positive rows move content upward. The system
// preserves opaque interiors, refreshes the stationary portrait, and
// stages the newly exposed backgrounds before the panel moves. The
// caller then paints exposed ink. ink_pad_y gives the number of rows
// free of ink at each end. For capability discovery send only the tag
// with y=0; supported firmware returns 1.
// FIXED_RAIL adds this record after the tag, before the scroll shapes.
// The track is stationary, 1..8 px wide, and horizontally disjoint from the
// scroll shapes. Both track and thumb lie within the screen. Thumb Y is
// absolute. Probe with the tag alone and y=0; old firmware accepts the
// original BACKDROP tag. The return codes are the same as for BACKDROP.
typedef struct { uint8_t x,w,y,h,thumb_y,thumb_h; uint16_t track,thumb; } x622_scroll_rail_t;
typedef struct { int16_t x,y; uint16_t w,h,fill; uint8_t radius,ink_pad_y; } x622_scroll_shape_t;
typedef struct {
    uint8_t tag, version, radius, opacity;
    int16_t x, y;
    uint16_t width, height, fill, ink;
    int16_t mask_x, mask_y;
    uint16_t mask_width, mask_height;
} x622_gfx_layer_t;
#pragma pack(pop)


#if defined(__cplusplus)
static_assert(sizeof(x622_gfx_layer_t)==24, "gfx layer ABI");
#else
_Static_assert(sizeof(x622_gfx_layer_t)==24, "gfx layer ABI");
#endif
