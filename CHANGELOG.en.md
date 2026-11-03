# Changelog

*[Deutsche Version](CHANGELOG.md)*

## v2.1.21 (2026-12-12)

### New
- **Signed updates:** every firmware now carries a digital signature from WetterCube. The cube checks it with every update over the network before it switches to the new firmware; unsigned, modified or foreign-signed firmware is refused. This way nobody can slip other software onto the device through the update path.

### Note
- From this version on, older unsigned versions can no longer be installed over the network, only over USB (web installer).
