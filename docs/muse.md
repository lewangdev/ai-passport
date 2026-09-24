<p align="right"><a href="muse.zh_CN.md">简体中文</a> · <strong>English</strong></p>

# Muse companion

## Experience

An offline plush companion adapted from the supplied five-second silent video.
Startup opens a dedicated black portrait stage, not the hardware-test menu.
The cream plush, black beret, red scarf, striped shirt, head tilts, raised hands,
sway and blinking come from the recorded sequence. This is frame-based playback,
not a procedural character rig or additional unseen animations.

The enclosure and strap are removed. A small black cutout remains where the
reference camera obscures the hat; hidden details and hands already clipped in
the source cannot be faithfully recovered from this recording.

## Controls

- Startup: repeat the complete sequence.
- OK: pause/resume the current pose.
- UP: replay the selected sequence.
- DOWN: cycle ALL (0–5 s), HELLO (0–2 s), DANCE (2–5 s).
- Battery icon at top right; a question mark means unavailable.
- The control legend hides after seven seconds and returns on input.

The source is resampled from 30 to 20 fps at its original speed, with an added
250 ms last-to-first dissolve. Hardware frame rate still requires measurement.
No networking, audio or persistent writes are added. The source has no audio.

## Assets and implementation

- Source: [`../assets/video/muse.mp4`](../assets/video/muse.mp4).
- Asset: [`../assets/images/muse/animation.muse`](../assets/images/muse/animation.muse).
- Run `python3 tools/prepare_muse.py` with ffmpeg and Pillow to regenerate.
- Format: 12-byte little-endian header, 512-byte RGB565 palette, 100 indexed
  216 × 228 frames, totaling 4,925,324 bytes in read-only Flash.
- One 98,496-byte RGB565 frame buffer. The BSP DMA buffer and LVGL pool stay
  unchanged. No whole-video RAM allocation or second frame buffer.
- Pure C playback state and checked decoder; button callbacks only enqueue.
  Application-owned updates and frame writes hold the LVGL lock. Battery I/O
  occurs outside it. There are no page deletions, UI timers or transitions.
- The minimal 8 MB partition table is unchanged. This large application may
  overwrite regions used by older custom layouts. Do not assume old application
  data survives; merged flashing can reset NVS as well.

Artwork is user supplied; redistribution rights are unverified. The repository
MIT license does not grant rights to this video or derived animation.

## Validation

`./tools/validate.sh` tests malformed assets, all 100 frames, decoder bounds,
pause/resume, replay, clip changes and time wrap, plus the repository checks and
firmware build. The [contact sheet](../assets/images/muse/contact.png) contains
extracted reference frames, not device screenshots.

Pending device acceptance: colors/orientation, buttons, sustained playback and
heap, smoothness/loop seam, battery fallback and 30 px corners. Flashing requires
approval for the exact firmware and its stored-data impact.
