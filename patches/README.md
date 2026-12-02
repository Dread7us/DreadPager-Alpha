# Official library overlays

Pinned upstream and SHA-256 values are in manifest.json. Setup rejects unknown local modifications.

- LV_Helper.h: enable upstream framebuffer mirroring for visual verification.
- GPS.cpp: preserve missing GSV elevation/azimuth as -1 rather than false zero-angle positions.

Both overlays retain the official MIT notice. No hardware pin remapping or power-limit changes are made.
