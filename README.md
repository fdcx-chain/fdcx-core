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
| Binaries | `fdcxd`, `fdcx-cli`, GUI `fdcx-qt` (FearDC Core); config `fdcx.conf`, data dir `~/.fdcx` |

> Status: **testnet is live.** Mainnet genesis + launch are pending.

Build
-----

See **[COMPILE-FDCX.md](COMPILE-FDCX.md)**: Linux and Windows (cross-compiled, with the
installer and zip) through `depends`. Bitcoin Core's own build guides stay in
[`doc/build-*.md`](/doc). It produces `fdcxd` (daemon), `fdcx-cli`, `fdcx-qt` and the other
`fdcx-*` tools.

Components
----------

| Repository | What |
| --- | --- |
| this one | The node — `fdcxd` / `fdcx-cli` / `fdcx-qt`, consensus, wallet, GUI |
| [fdcx-hash](https://github.com/fdcx-chain/fdcx-hash) | FDCXHash proof-of-work library, here as the submodule [`src/fdcx-hash/`](src/fdcx-hash) |
| [fdcx-miner](https://github.com/fdcx-chain/fdcx-miner) | `fdcxminer` — OpenCL GPU miner |
| [fdcx-pool](https://github.com/fdcx-chain/fdcx-pool) | `fdcxpool` — mining pool + stratum server with PPLNS payout |
| [fdcx-explorer](https://github.com/fdcx-chain/fdcx-explorer) | Block explorer and the wallet API of the FearDC client |
| [fdcx-electrs](https://github.com/fdcx-chain/fdcx-electrs) | Electrum server, the address index of the explorer |
| [fdcx-dcrelay](https://github.com/fdcx-chain/fdcx-dcrelay) | Relay for FDCX address checks between FearDC clients that can not reach each other |

License & provenance
--------------------

Released under the MIT license — see [COPYING](COPYING). FDCX is a fork of Bitcoin Core; the
upstream project README is preserved as [BITCOINCORE.md](BITCOINCORE.md), and
upstream documentation lives in the [doc folder](/doc). The fork's own history is in
[CHANGELOG.md](CHANGELOG.md).
