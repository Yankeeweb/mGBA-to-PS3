# mGBA PS3 — Artwork HTTPS + cache test V2 (libcurl)

This is a separate diagnostic package. It does not link mGBA, RSX, audio, controller input, or the FAST + GPU runtime.

## Why V2 exists
V1 reached NET_STACK_READY, HTTP_READY and HTTPS_READY but failed at httpSendRequest with 0x80710A06. V2 replaces the firmware HTTP/HTTPS client with libcurl 7.64.1 built for PSL1GHT against PolarSSL 1.3.9. It explicitly requests TLS 1.2 and keeps peer and hostname verification enabled.

A pinned Certifi CA bundle is embedded into the diagnostic executable and written to /dev_hdd0/tmp/mgba_artwork_cacert_v2.pem. No certificate verification bypass or HTTP downgrade is used.

## Package
- Title: mGBA PS3 Artwork CURL TLS Cache Test V2
- APPID: MGBA00019
- PKG: mgba_ps3_artwork_curl_test_v2.pkg

## PS3 paths
- Log: /dev_hdd0/tmp/mgba_artwork_curl_v2.txt
- Cached PNG: /dev_hdd0/tmp/mgba_artwork_curl_v2.png
- Temporary PNG: /dev_hdd0/tmp/mgba_artwork_curl_v2.png.part
- CA bundle: /dev_hdd0/tmp/mgba_artwork_cacert_v2.pem

## Expected first run
CACHE_MISS, NET_STACK_READY, CURL_GLOBAL_READY, CURL_TLS12_REQUEST, CURL_RESULT=0, HTTP_STATUS=200, DOWNLOAD_BYTES=7763, IMAGE_SAVED, SUCCESS_DOWNLOADED_AND_VERIFIED, TEST_COMPLETE_OK.

## Expected second run
CACHE_HIT, CACHE_BYTES=7763, SUCCESS_CACHE_REUSED, TEST_COMPLETE_OK. The second run does not initialize networking.

V2 has not been tested on a physical PS3 until a user returns its log. Build success alone does not prove TLS compatibility or console connectivity.
