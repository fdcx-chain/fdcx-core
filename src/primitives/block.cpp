// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-present The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <primitives/block.h>

#include <fdcx-hash/fdcxhash.h>
#include <hash.h>
#include <streams.h>
#include <tinyformat.h>

#include <memory>
#include <sstream>

uint256 CBlockHeader::GetHash() const
{
    return (HashWriter{} << *this).GetHash();
}

uint256 CBlockHeader::GetPoWHash() const
{
    // Serialize the 80-byte header exactly as it is hashed for consensus.
    DataStream ss;
    ss << *this;

    // FDCXHash light-cache context, built once on first use (thread-safe static init).
    static FDCXHash::fdcxhash_context* const ctx = FDCXHash::get_context(/*full=*/false);

    uint256 powhash;
    FDCXHash::hash(powhash.begin(), ctx,
                   reinterpret_cast<const uint8_t*>(ss.data()), ss.size());
    return powhash;
}

std::string CBlock::ToString() const
{
    std::stringstream s;
    s << strprintf("CBlock(hash=%s, ver=0x%08x, hashPrevBlock=%s, hashMerkleRoot=%s, nTime=%u, nBits=%08x, nNonce=%u, vtx=%u)\n",
        GetHash().ToString(),
        nVersion,
        hashPrevBlock.ToString(),
        hashMerkleRoot.ToString(),
        nTime, nBits, nNonce,
        vtx.size());
    for (const auto& tx : vtx) {
        s << "  " << tx->ToString() << "\n";
    }
    return s.str();
}
