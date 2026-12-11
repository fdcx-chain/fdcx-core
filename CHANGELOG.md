# Changelog

Notable changes to the **FDCX (FearDC)** node. Upstream Bitcoin Core release notes are in
[doc/release-notes/](doc/release-notes) and [doc/release-notes.md](doc/release-notes.md).

## [32.1.1] - 2026-12-11

### Changed
- **Signed messages use the prefix `FDCX Signed Message:\n`**, so a Bitcoin signed message never verifies as an FDCX one.
  Messages signed with 32.1.0 do not verify with 32.1.1.
- Windows program metadata carries the FDCX names (`fdcxd.exe`, `fdcx-cli.exe`, `fdcx-tx.exe`, `fdcx-util.exe`,
  `fdcx-wallet.exe`, `fdcx.exe`); man pages are `doc/man/fdcx*.1`, made by `contrib/devtools/gen-manpages.py`.
- fdcx-hash copyright notices.

### Fixed
- macOS app icon.

## [32.1.0] - 2026-12-06

FDCX is Bitcoin Core forked into a fresh proof-of-work currency — a custom
ASIC-resistant PoW, its own network identity, and its own seed infrastructure.

### Changed
- **Merged Bitcoin Core v32.1.**
- **Difficulty retarget on every block.** Mainnet and testnet use aserti3-2d of Bitcoin Cash, anchored on
  block 1 and timed from the genesis block, half-life 288 blocks (4.8 hours), instead of Bitcoin's retarget
  every 20,160 blocks.
- **Mainnet difficulty floor and start.** The lowest difficulty is 1/256 of Bitcoin's difficulty 1, so the chain
  keeps one block a minute down to about 0.3 MH/s; block 1 starts at difficulty 1 (`nASERTStartBits`), about
  72 MH/s, independent of the genesis block's bits.
- **New testnet genesis** (`bcaff5c7…`, 2026-11-22) so the per-block retarget counts from a current time;
  testnet block 1 starts at difficulty 1/4, also when it comes more than two minutes after the genesis.
- **Mainnet starts from zero:** no minimum chain work or assumed-valid block yet, no Bitcoin UTXO snapshots
  or transaction statistics; headers-sync limits computed for 1-minute blocks. No testnet3 deprecation warning.
- **PoW: SHA-256d → FDCXHash.** `CBlockHeader::GetPoWHash()` and the consensus check sites route
  through **FDCXHash**, in the
  `fdcx-hash` submodule at `src/fdcx-hash/` (MPL-2.0), its known-answer digest checked by `fdcx_tests` in every
  build (and by `fdcxhash_selftest` when fdcx-hash is built alone). No extra block-header
  fields (fixed dataset).
- **FDCXHash once per block.** Headers the node already has, its own block index at startup and blocks read
  back from its own disk are not hashed with FDCXHash again; the block hash proves they are the checked ones.
- **Own names next to Bitcoin Core.** Windows installer `fdcx-win64-setup.exe` into `Program Files\FearDC Core` with the
  `fdcx:` link handler, macOS `FearDC-Qt.app` (`net.feardc.FearDC-Qt`), start-on-login as `FearDC Core.lnk` / `fdcx.desktop`.
- **Wallet defaults.** Sending works on a chain without fee estimates (fallback fee 1 fearcent/vB); new mainnet wallets
  derive at SLIP-44 coin type 3327 (`m/84h/3327h/0h`, like the FearDC wallet), testnet and regtest stay at 1h.
- **FDCX texts.** Bug reports go to `github.com/fdcx-chain/fdcx-core/issues`, security reports to FDCX (`SECURITY.md`); RPC help and errors say FDCX address,
  fearcents and FDCX network; `-help` lists only mainnet, testnet and regtest (Bitcoin's testnet4 and signet
  only with `-help-debug`), the Tor onion target is P2P+2 (3329, testnet 13329) clear of the RPC port; Windows readme, `contrib/init/fdcxd.service` and the `fdcx.conf` example generator are FDCX's.
- **Peer discovery is DNS-only.** Mainnet resolves `seed-base`, `seed-phobos` and
  `seed-deimos.feardc.net`, testnet its own `testnet-seed.feardc.net` (`vSeeds`); there are no hardcoded fixed-seed IPs, so a change of
  hosting provider never needs a client update. All Bitcoin DNS and fixed seeds are gone — a node
  never contacts the Bitcoin network.
- **User-facing rebrand (surface only).** Fee-rate display reads `fearcent/vB` and `FDCX/kvB`
  (from `CURRENCY_ATOM`/`CURRENCY_UNIT`); the RPC help/error strings that hardcoded `sat/vB` and
  `1BTC/kvB` are updated to match. GUI and installer icon assets are renamed `bitcoin*` → `fdcx*`,
  and the Windows GUI executable metadata is de-branded (`fdcx-qt.exe`). Internal C++ symbols,
  source filenames and code comments stay upstream-aligned so upstream security fixes cherry-pick
  cleanly.

### Fixed
- **GUI: restore-from-tray keeps the maximized state.** A window minimized to the tray while
  maximized returned as a small normal window — `GUIUtil::bringToFront()` always called
  `showNormal()`, which clears the `WindowMaximized` bit that a minimized-from-maximized window
  retains. It now restores with `showMaximized()` when that bit is set.
- **GUI: first-run intro shows FDCX's real launch year.** The welcome screen's "earliest
  transactions in `<year>`" was Bitcoin's hardcoded `2009`; it now derives the year from the
  genesis block's timestamp, so it's correct per network (and auto-correct once the mainnet
  genesis is mined).

### Removed
- **Fixed-seed subsystem.** Deleted `src/chainparamsseeds.h` and `contrib/seeds/`
  (`generate-seeds.py`, `makeseeds.py`, the node lists) — unused under DNS-only seeding.
- **The Bitcoin `.xpm` icon set** (`share/pixmaps/*.xpm`) — never compiled in, and XPM lacks an
  alpha channel; the GUI icon is PNG (via the Qt resource) and Windows uses `.ico`.
