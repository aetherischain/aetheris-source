Aetheris Core (`AETH`)
======================

https://aetherischain.com

What is Aetheris?
-----------------

Aetheris (`AETH`) is an independent, open-source Layer 1 UTXO blockchain launched on December 17, 2025. It combines **Scrypt Proof of Work (PoW)** mining and **Proof of Stake v3 (PoS v3)** participation, with native addresses beginning with `A`.

Aetheris Core (`v13.3.0`) is the reference full-node and wallet implementation, derived from Bitcoin Core `0.13.2` with Scrypt PoW and PoS v3 patches under the MIT License.

### Key Network Parameters

| Parameter | Value |
| :--- | :--- |
| **Native Coin / Ticker** | Aetheris (`AETH`), 8 decimals |
| **Consensus** | Hybrid Scrypt PoW + PoS v3 |
| **Target Block Spacing** | 5 minutes (~288 blocks/day) |
| **Difficulty Retarget** | 10 minutes |
| **PoW Block Reward** | 120 AETH (active through block `7,000,000`) |
| **PoS v3 Block Reward** | 40 AETH (default: 34 AETH staker / 6 AETH DevFund; 15% default donation is user-configurable down to 0% in wallet settings) |
| **Supply Cap & Halving** | No hard cap defined in code; no halving schedule (fixed per-block issuance) |
| **Minimum Stake Age** | 8 hours |
| **Coinbase / Coinstake Maturity** | 10 blocks |
| **Recommended Confirmations** | 6 blocks (~30 minutes nominal settlement time) |
| **Default Ports** | P2P: `25198` · RPC: `25197` |

Official Resources & Security
-----------------------------

* **Official Website:** https://aetherischain.com
* **Whitepaper v2.0:** https://aetherischain.com/white-paper-aetheris-aeth/
* **Signed Releases & Checksums:** https://github.com/aetherischain/aetheris-source/releases
* **Block Explorer:** https://aetherischain.go.ro/
* **Official NOMP Mining Pool:** https://aetherischain.go.ro:8080/
* **Security Policy & PGP Verification:** [SECURITY.md](SECURITY.md) · [`Aetheris-Signing-Key.asc`](Aetheris-Signing-Key.asc) (`9E12 8336 2B18 335C A2A6 5D24 F897 B50E 8383 32DE`)
* **Community:** [Discord](https://discord.gg/PykGYppcDy) · [Bitcointalk ANN](https://bitcointalk.org/index.php?topic=5570332.0)

> **Security notice:** No independent third-party security audit has been commissioned yet. Always verify `SHA256SUMS.txt` and detached PGP signatures (`SHA256SUMS.txt.asc`) before running release binaries. See [SECURITY.md](SECURITY.md) for verification commands and vulnerability reporting.

License
-------

Aetheris is released under the terms of the MIT license. See [COPYING](COPYING) for more information or see https://opensource.org/licenses/MIT.

Development Process
-------------------

The `main` branch holds active integration changes and may not always represent a tagged release. Official tagged releases and PGP-signed release archives are published under [Releases](https://github.com/aetherischain/aetheris-source/releases).

* Change log: [CHANGELOG.md](CHANGELOG.md)
* Contribution workflow: [CONTRIBUTING.md](CONTRIBUTING.md)
* Automated CI & static analysis: Linux build verification runs via GitHub Actions (`.github/workflows/ci.yml`), and C/C++ static security scanning runs via GitHub CodeQL.

Testing
-------

Testing and code review are essential for a security-critical cryptocurrency project. Please review and test pull requests before deployment.

### Automated Testing

Developers are encouraged to write [unit tests](doc/unit-tests.md) for new code and submit tests for existing code. Unit tests can be compiled and run (assuming they were not disabled in `./configure`) with:

```bash
make check
```

RPC regression and integration tests live in [`qa/`](qa) and can be run (once test dependencies are installed) with:

```bash
qa/pull-tester/rpc-tests.py
```

### Manual Quality Assurance (QA) Testing

Changes should be tested independently whenever possible. Include a clear test plan in pull request descriptions for consensus, networking, or wallet changes.

Building on Ubuntu Server 22.04
-------------------------------

Update your Ubuntu server and install build dependencies:

```bash
sudo apt-get update && sudo apt-get upgrade -y
sudo apt-get install make automake cmake curl g++-multilib libtool binutils-gold bsdmainutils pkg-config python3 patch bison -y
```

Clone the repository:

```bash
mkdir -p ~/source_code && cd ~/source_code
git clone https://github.com/aetherischain/aetheris-source.git
cd aetheris-source
```

### 64-bit (`x86_64-pc-linux-gnu`)

```bash
PATH=$(echo "$PATH" | sed -e 's/:\/mnt.*//g')
cd depends
make HOST=x86_64-pc-linux-gnu
cd ..

./autogen.sh
CONFIG_SITE=$PWD/depends/x86_64-pc-linux-gnu/share/config.site ./configure --prefix=/
make
```

### 32-bit (`i686-pc-linux-gnu`)

```bash
make clean
PATH=$(echo "$PATH" | sed -e 's/:\/mnt.*//g')
cd depends
make HOST=i686-pc-linux-gnu
cd ..

./autogen.sh
CONFIG_SITE=$PWD/depends/i686-pc-linux-gnu/share/config.site ./configure --prefix=/
make
```

Compiled GUI binaries are placed in `src/qt/` and the daemon/CLI tools (`aetherisd`, `aetheris-cli`, `aetheris-tx`) are placed in `src/`.
