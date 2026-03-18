# Phase Browser

Sovereignty browser overlay for Chromium with native IPFS and Tor support.

## Structure

```
components/
  ipfs/           # IPFS protocol handler, URL loader, content routing
  tor/            # Tor process manager, onion interceptor, hidden services
  sovereignty/    # Shared orchestration layer (pipe registry, interceptor, logging)
chrome/           # Chromium tree additions (settings UI, Android fragments)
patches/chromium/ # Per-file patches against upstream Chromium source
build/            # Cross-compilation tooling (Dockerfile, Makefile, build scripts)
```

## Build

See [build/BUILD_GUIDE.md](build/BUILD_GUIDE.md) for full instructions.
