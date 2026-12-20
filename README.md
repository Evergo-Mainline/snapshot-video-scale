# snapshot-video-scale

`LD_PRELOAD` helper for GNOME Snapshot on the MT6833 evergo port.

It configures the GStreamer elements that Snapshot adds to its recording
pipeline:

- limits the VP8 video branch to a 768-pixel width while preserving aspect
  ratio;
- replaces Snapshot's 2000 b/s VP8 target bitrate with 2 Mb/s;
- disables dithering and selects bilinear scaling with linear chroma
  resampling on `videoconvert` / `videoscale`;
- keeps the only-enabled-process check to `snapshot`.

## Build

```sh
aarch64-linux-gnu-gcc-13 -shared -fPIC -O2 -Wall -Wextra \
    -o libsnapshot-video-scale.so snapshot-video-scale.c -ldl
```

## Deploy

Install the shared object and start Snapshot with it preloaded, for example
through its launcher/service environment:

```sh
install -m 755 libsnapshot-video-scale.so /usr/local/lib/libsnapshot-video-scale.so
LD_PRELOAD=/usr/local/lib/libsnapshot-video-scale.so snapshot
```

## Environment overrides

- `SNAPSHOT_VIDEO_WIDTH`: VP8 restriction width (default `768`)
- `SNAPSHOT_VIDEO_BITRATE`: VP8 target bitrate in bits/s (default `2000000`)

## License

MIT, see `LICENSE`.
