# Map integration checkpoint — 2026-11-29

- Current branch: `platformio-unified-r30h20`.
- The Remote renders licensed SD RGB565 map packs with boat-up orientation, GPS/waypoint/Home/route overlays, source selection, attribution, and explicit unavailable, out-of-coverage and SD tile-read error messages.
- The authorized Google Maps Platform client, secure key provisioning, HTTPS session handling, transient image decoder, and online attribution path are not implemented. AUTO currently selects offline SD; ONLINE reports unavailable.
- Exact code commit `0c17f1fc4ca23dcb515194bd34fa1ec439730e83`: Boat and Remote PlatformIO builds passed; Remote host checks, source inventory, and ZIP packaging passed. Hardware Waveshare/SD behavior remains unverified.
- Local shell Git fetch still fails DNS resolution for `github.com`; the connected GitHub service is used to sync the branch. Source trees are compared before updating the remote ref.
- Next: continue provider-independent offline diagnostics; proceed with Google online integration after credential provisioning, TLS, API session, image decoding, attribution and transient-buffer design are ready.
