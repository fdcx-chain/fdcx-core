// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-present The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_POW_H
#define BITCOIN_POW_H

#include <consensus/params.h>

#include <cstdint>

class CBlockHeader;
class CBlockIndex;
class uint256;
class arith_uint256;

/**
 * Convert nBits value to target.
 *
 * @param[in] nBits     compact representation of the target
 * @param[in] pow_limit PoW limit (consensus parameter)
 *
 * @return              the proof-of-work target or nullopt if the nBits value
 *                      is invalid (due to overflow or exceeding pow_limit)
 */
std::optional<arith_uint256> DeriveTarget(unsigned int nBits, uint256 pow_limit);

unsigned int GetNextWorkRequired(const CBlockIndex* pindexLast, const CBlockHeader *pblock, const Consensus::Params&);
unsigned int CalculateNextWorkRequired(const CBlockIndex* pindexLast, int64_t nFirstBlockTime, const Consensus::Params&);

/**
 * FDCX per-block retarget, aserti3-2d of Bitcoin Cash with block 1 as anchor.
 *
 * The target doubles for every half_life the chain is behind schedule and halves for every half_life it is
 * ahead: ref_target * 2^((time_diff - spacing * (height_diff + 1)) / half_life), in 16.16 fixed point with
 * the cubic 2^x approximation of the spec, so every node gets the same bits.
 *
 * @param[in] ref_target  target of the anchor block, 0 < ref_target <= pow_limit
 * @param[in] spacing     target block spacing in seconds
 * @param[in] time_diff   time of the previous block minus time of the anchor block's parent
 * @param[in] height_diff height of the previous block minus height of the anchor block, >= 0
 * @param[in] pow_limit   easiest target allowed
 * @param[in] half_life   seconds of schedule difference that double or halve the target, > 0
 *
 * @return                target of the next block, from 1 up to pow_limit
 */
arith_uint256 CalculateASERT(const arith_uint256& ref_target, int64_t spacing, int64_t time_diff, int64_t height_diff, const arith_uint256& pow_limit, int64_t half_life);

/** Check whether a block hash satisfies the proof-of-work requirement specified by nBits */
bool CheckProofOfWork(uint256 hash, unsigned int nBits, const Consensus::Params&);
bool CheckProofOfWorkImpl(uint256 hash, unsigned int nBits, const Consensus::Params&);

/**
 * Return false if the proof-of-work requirement specified by new_nbits at a
 * given height is not possible, given the proof-of-work on the prior block as
 * specified by old_nbits.
 *
 * This function only checks that the new value is within a factor of 4 of the
 * old value for blocks at the difficulty adjustment interval, and otherwise
 * requires the values to be the same.
 *
 * Always returns true on networks where min difficulty blocks are allowed,
 * such as regtest/testnet, and on networks with the per-block retarget
 * (nASERTHalfLife), where every block changes the target.
 */
bool PermittedDifficultyTransition(const Consensus::Params& params, int64_t height, uint32_t old_nbits, uint32_t new_nbits);

#endif // BITCOIN_POW_H
