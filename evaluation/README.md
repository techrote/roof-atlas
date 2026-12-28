# Salt Choir development builds

## Handheld · Grow Ladder

**Measured on COM19** · [7e565d0 Hybrid](7e565d0/roof-atlas-cyd-010-dev-hybrid.zip) · [SHA-256](7e565d0/SHA256SUMS.txt) · [Side-by-side timings](../docs/salt-choir/lighting.md). **fc018d9 is a comparison build.** It improved entry but slowed down in four frames of the dense walk.

[Parallel lighting and strip lookahead](https://github.com/techrote/roof-atlas/commit/fc018d9287a545ba626bcc2ff4276fc14860194f) for classic 4 MiB ESP32-2432S028R. Choose an experimental ZIP by starting renderer. Each includes all three styles, the application, a full image, source revision, installation guide and checksums.

[**Hybrid**](fc018d9/roof-atlas-cyd-010-dev-hybrid.zip) · [Stone](fc018d9/roof-atlas-cyd-010-dev-stone.zip) · [Neon](fc018d9/roof-atlas-cyd-010-dev-neon.zip) · [SHA-256](fc018d9/SHA256SUMS.txt) · [COM19 comparison](../docs/salt-choir/lighting.md)

Read [install and recovery](../docs/CYD-010.md) first. Keep downloads from different folders separate because the archive names repeat. **Full images erase saves.** The previous [parallel lighting pass](7e565d0/) and the [Breach control](f23aec0/) retain their application images for compatible boards. Neither a clean install nor physical rollback is qualified here.

## Browser and reference firmware · Breach

Use [f23aec0](f23aec0/) for the Breach revision, with the broken drain and shadowed landing. The [chapter guide](../docs/salt-choir.md) covers the route and lighting. [Source](https://github.com/techrote/roof-atlas/tree/f23aec01e3659882d5eec53d8145b32d34ee4efb) · [SHA-256](f23aec0/SHA256SUMS.txt)

- **Browser** — Extract [Salt-Choir-010-web.zip](f23aec0/Salt-Choir-010-web.zip), open index.html and select **Board Salt Choir**. Keep concept.html beside it.
- **Classic CYD** — Choose [Hybrid](f23aec0/roof-atlas-cyd-010-dev-hybrid.zip), [Stone](f23aec0/roof-atlas-cyd-010-dev-stone.zip) or [Neon](f23aec0/roof-atlas-cyd-010-dev-neon.zip). All are experimental 4 MiB ESP32-2432S028R builds. Read [install and recovery](../docs/CYD-010.md) first. Only the Hybrid application was installed on hardware. Full images overwrite all saves.

Compare [the previous Oxide landing](ab0f344/) with the new one in the [same-board report](../docs/salt-choir/hardware.md). The earlier [Rootbound build](0686194/) has its own [snapshot](https://github.com/techrote/roof-atlas/tree/snapshot/rootbound-010). The [first pass](edd0c05/) and [earlier jungle build](78426cb/) remain here for the hardware comparisons. The [published releases](https://github.com/techrote/roof-atlas/releases) have their own assets and version tags.
