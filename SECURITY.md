# Security Policy — Aetheris Core

## Security Architecture & Verification ("Don't Trust, Verify")

Aetheris Core (`AETH`) is open-source software released under the MIT License, derived from Bitcoin Core `0.13.2` with hybrid Scrypt Proof-of-Work and BlackCoin/Qtum-style Proof-of-Stake v3 consensus.

- **Public Audit & Review Status:** Aetheris is a fair-launch open-source project without VC backing; no paid third-party commercial security audit has been commissioned yet. Instead, all consensus, networking, wallet, and build scripts are fully public for independent review.
- **Automated Static Analysis:** Public security scanning runs automatically via **GitHub CodeQL** (`Security → Code scanning` tab) on every push to `main`.
- **Reproducible CI Builds:** Linux daemon & CLI builds are compiled transparently from source via GitHub Actions (`.github/workflows/ci.yml`).

---

## Verifying Official Release Binaries (SHA-256 & PGP)

Every official release publishes `SHA256SUMS.txt` alongside a detached PGP signature `SHA256SUMS.txt.asc` signed by the **Aetheris Release Signing Key**:

- **Signing Key:** `Aetheris Release Signing <aetheris@aetherischain.com>`
- **Fingerprint:** `9E12 8336 2B18 335C A2A6 5D24 F897 B50E 8383 32DE`
- **Public Key:** [`Aetheris-Signing-Key.asc`](./Aetheris-Signing-Key.asc)

```bash
# 1. Import the official Aetheris public key
gpg --import Aetheris-Signing-Key.asc

# 2. Verify the PGP signature on SHA256SUMS.txt
gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt

# 3. Verify your downloaded archive matches the signed checksum
sha256sum -c --ignore-missing SHA256SUMS.txt
```

---

## Reporting a Vulnerability

If you discover a security vulnerability in Aetheris Core, consensus validation, P2P networking, or official infrastructure, please report it responsibly without public exploitation first:

- **Email:** `aetheris@aetherischain.com`
- **Community / Maintainer Contact:** https://discord.gg/PykGYppcDy

Please include reproduction steps, affected component/version, and impact details.
