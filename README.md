FDCX — FearDC
=============

**FDCX** (FearDC) is a proof-of-work cryptocurrency: a fork of
[Bitcoin Core](https://bitcoincore.org) with a **custom, ASIC-resistant proof-of-work**
replacing SHA-256d. The node connects to the FDCX peer-to-peer network to download and fully
validate blocks and transactions, and includes an optional wallet and GUI.

Ticker **FDCX** · name **FearDC** · pure PoW currency (no premine, no dev tax, no asset layer).

Proof-of-work: FDCXHash
-----------------------

FDCX replaces SHA-256d with **FDCXHash** — a FishHash-family, memory-hard algorithm
(Ethash-lineage DAG + BLAKE3) with a **coin-specific light-cache seed**
(`SHA-256("FDCXHash v1")`). The custom seed puts FDCX off the stock-FishHash rental market, so
off-the-shelf miners and rented hashpower can't mine it — a normal person with a GPU has a real
early shot. Implementation: [`src/fdcx-hash/`](src/fdcx-hash) (linked by the node, miner and
pool as the single source of truth).

Network parameters
------------------

| | Value |
| --- | --- |
| Block reward | 64 FDCX (flat) |
| Block time | 1 minute |
| Max supply | 3,335,442,368 FDCX |
| P2P / RPC port | 3327 / 3328 (mainnet) · 13327 / 13328 (testnet) |
| Binaries | `fdcxd`, `fdcx-cli` (config `fdcx.conf`, data dir `~/.fdcx`) |

> Status: **testnet is live.** Mainnet genesis + launch are pending.

Build
-----

The node builds with CMake on Linux, macOS and Windows — see the
[`doc/build-*.md`](/doc) guides (unchanged from the upstream toolchain). It produces `fdcxd`
(daemon) and `fdcx-cli`.

Components
----------

| Path | What |
| --- | --- |
| (repo root) | The node — `fdcxd` / `fdcx-cli`, consensus, wallet, GUI |
| [`src/fdcx-hash/`](src/fdcx-hash) | FDCXHash proof-of-work library |
| [`src/fdcx-miner/`](src/fdcx-miner) | `fdcxminer` — OpenCL GPU miner ([README](src/fdcx-miner/README.md)) |
| [`src/fdcx-pool/`](src/fdcx-pool) | `fdcxpool` — mining pool + stratum server ([README](src/fdcx-pool/README.md)) |

License & provenance
--------------------

Released under the MIT license — see [COPYING](COPYING). FDCX is a fork of Bitcoin Core; the
upstream project README is preserved as [README-BITCOINCORE.md](README-BITCOINCORE.md), and
upstream documentation lives in the [doc folder](/doc). The fork's own history is in
[CHANGELOG.md](CHANGELOG.md).
