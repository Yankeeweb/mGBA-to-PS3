# mGBA PS3 — Artwork HTTPS + local cache test V1

Standalone diagnostic package. It does not link mGBA, RSX, audio, controller input, or the FAST + GPU runtime.

## Purpose

1. On first launch, initialize the PS3 network, HTTP, HTTPS and SSL modules.
2. Download one real GBA image: the Pokémon Emerald title-screen thumbnail from Libretro Thumbnails.
3. Require HTTP 200, the pinned expected content length (7,763 bytes), and a valid PNG signature.
4. Write to a temporary .part file and rename it into the cache only after validation.
5. On later launches, validate the local PNG and report a cache hit without initializing networking or contacting the server.

The asset URL is pinned to a repository tree revision.

## Package identity

- Title: mGBA PS3 Artwork HTTPS Cache Test V1
- APPID: MGBA00018
- Target: mgba_ps3_artwork_net_test_v1.pkg

## PS3 paths

- Log: /dev_hdd0/tmp/mgba_artwork_net_test_v1.txt
- Cached image: /dev_hdd0/tmp/mgba_artwork_net_v1.png
- Temporary file: /dev_hdd0/tmp/mgba_artwork_net_v1.png.part

## Expected first launch

CACHE_MISS, NET_STACK_READY, HTTP_READY, HTTPS_READY, HTTPS_REQUEST_SENT, HTTP_STATUS=200, HTTP_CONTENT_LENGTH=7763, DOWNLOAD_BYTES=7763, IMAGE_SAVED, SUCCESS_DOWNLOADED_AND_VERIFIED, TEST_COMPLETE_OK.

## Expected second launch

CACHE_HIT, CACHE_BYTES=7763, SUCCESS_CACHE_REUSED, TEST_COMPLETE_OK.

The second launch should not initialize network modules or make an HTTP request. It can be repeated with the PS3 disconnected to prove offline cache use.

## Test procedure

1. Install the PKG with HEN enabled.
2. Launch once while the PS3 is connected to the Internet.
3. Retrieve /dev_hdd0/tmp/mgba_artwork_net_test_v1.txt with FileZilla.
4. Confirm /dev_hdd0/tmp/mgba_artwork_net_v1.png exists and is 7,763 bytes.
5. Launch the same test again and confirm CACHE_HIT.
6. Optional: disconnect the PS3 before the second launch. Cache validation should still pass.

## Scope

This test downloads and verifies a PNG; it does not yet decode or display it. A successful build is not proof of network operation: only the log from the physical PS3 validates HTTPS and caching. TLS failures are recorded; there is no HTTP downgrade. No production frontend code is modified.
