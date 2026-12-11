// Copyright (c) 2026-present FearDC Team
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

// FDCX: tests of the FDCX rules (FDCXHash known answer, emission, network identity, genesis, difficulty floor and
// start, per-block retarget, proof of work checked once per block read). Bitcoin's own tests stay unchanged so upstream
// merges stay clean; the ones that expect Bitcoin values are listed as known failures outside the repo.

#include <arith_uint256.h>
#include <chain.h>
#include <chainparams.h>
#include <common/signmessage.h>
#include <consensus/amount.h>
#include <fdcx-hash/fdcxhash.h>
#include <flatfile.h>
#include <key.h>
#include <node/blockstorage.h>
#include <node/kernel_notifications.h>
#include <pow.h>
#include <primitives/block.h>
#include <test/util/common.h>
#include <test/util/setup_common.h>
#include <uint256.h>
#include <util/chaintype.h>
#include <util/strencodings.h>
#include <validation.h>

#include <boost/test/unit_test.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace {

// blocks[i] at start_time + i * spacing, linked by pprev; genesis gets genesis_bits, the others bits
void MakeChain(std::vector<CBlockIndex>& blocks, uint32_t start_time, int64_t spacing, uint32_t genesis_bits, uint32_t bits)
{
    for (size_t i = 0; i < blocks.size(); ++i) {
        blocks[i].pprev = i ? &blocks[i - 1] : nullptr;
        blocks[i].nHeight = static_cast<int>(i);
        blocks[i].nTime = static_cast<uint32_t>(start_time + static_cast<int64_t>(i) * spacing);
        blocks[i].nBits = i ? bits : genesis_bits;
    }
}

} // namespace

BOOST_FIXTURE_TEST_SUITE(fdcx_tests, BasicTestingSetup)

BOOST_AUTO_TEST_CASE(fdcx_hash_known_answer)
{
    // FDCXHash with the light cache the node uses gives the digest pinned in
    // src/fdcx-hash/fdcxhash_selftest.cpp; a change of seed or algorithm is a hard fork and must fail here
    const std::string msg{"the quick brown fox jumps over the lazy dog"};
    const FDCXHash::fdcxhash_context* ctx = FDCXHash::get_context(/*full=*/false);
    uint8_t out[32];
    FDCXHash::hash(out, ctx, reinterpret_cast<const uint8_t*>(msg.data()), msg.size());
    BOOST_CHECK_EQUAL(HexStr(out), "cf1263e09f9db74b3f11f908004106860ce4abfb0a9bdf740bb3f06177e454e9");
}

BOOST_AUTO_TEST_CASE(fdcx_emission)
{
    const auto params = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto& consensus = params->GetConsensus();

    // flat 64 FDCX for heights 1..52,116,287, nothing before and after
    BOOST_CHECK_EQUAL(GetBlockSubsidy(0, consensus), 0);
    BOOST_CHECK_EQUAL(GetBlockSubsidy(1, consensus), 64 * COIN);
    BOOST_CHECK_EQUAL(GetBlockSubsidy(52116287, consensus), 64 * COIN);
    BOOST_CHECK_EQUAL(GetBlockSubsidy(52116288, consensus), 0);

    // the cap is exactly the sum of all subsidies
    BOOST_CHECK_EQUAL(int64_t{52116287} * 64 * COIN, MAX_MONEY);
    BOOST_CHECK_EQUAL(MAX_MONEY, int64_t{3335442368} * COIN);
    BOOST_CHECK(MoneyRange(MAX_MONEY));
    BOOST_CHECK(!MoneyRange(MAX_MONEY + 1));
}

BOOST_AUTO_TEST_CASE(fdcx_network_identity)
{
    const auto main_params = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto test_params = CreateChainParams(*m_node.args, ChainType::TESTNET);
    const auto reg_params = CreateChainParams(*m_node.args, ChainType::REGTEST);

    BOOST_CHECK_EQUAL(main_params->Bech32HRP(), "fdcx");
    BOOST_CHECK_EQUAL(test_params->Bech32HRP(), "tfdcx");
    BOOST_CHECK_EQUAL(reg_params->Bech32HRP(), "rfdcx");

    BOOST_CHECK(main_params->Base58Prefix(CChainParams::PUBKEY_ADDRESS) == std::vector<unsigned char>{35});
    BOOST_CHECK(main_params->Base58Prefix(CChainParams::SCRIPT_ADDRESS) == std::vector<unsigned char>{40});
    BOOST_CHECK(main_params->Base58Prefix(CChainParams::SECRET_KEY) == std::vector<unsigned char>{163});

    BOOST_CHECK_EQUAL(main_params->GetDefaultPort(), 3327);
    BOOST_CHECK_EQUAL(test_params->GetDefaultPort(), 13327);
    BOOST_CHECK_EQUAL(reg_params->GetDefaultPort(), 13444);

    // DNS seeds only, never Bitcoin's; testnet has its own name, never the mainnet seeds
    BOOST_CHECK(main_params->FixedSeeds().empty());
    BOOST_CHECK(test_params->FixedSeeds().empty());
    BOOST_CHECK(!main_params->DNSSeeds().empty());

    for (const auto& seed : main_params->DNSSeeds()) {
        BOOST_CHECK(seed.ends_with(".feardc.net."));
    }

    BOOST_CHECK(test_params->DNSSeeds() == std::vector<std::string>{"testnet-seed.feardc.net."});
}

BOOST_AUTO_TEST_CASE(fdcx_message_signing)
{
    // signed messages carry FDCX's own prefix, so a Bitcoin signed message of the same key never verifies as an FDCX one
    BOOST_CHECK_EQUAL(MESSAGE_MAGIC, "FDCX Signed Message:\n");

    const std::array<unsigned char, 32> privkey_bytes{
        0xD9, 0x7F, 0x51, 0x08, 0xF1, 0x1C, 0xDA, 0x6E,
        0xEE, 0xBA, 0xAA, 0x42, 0x0F, 0xEF, 0x07, 0x26,
        0xB1, 0xF8, 0x98, 0x06, 0x0B, 0x98, 0x48, 0x9F,
        0xA3, 0x09, 0x84, 0x63, 0xC0, 0x03, 0x28, 0x66};
    const std::string address{"FA2YR454H8VDxg2xyySSttASkeeLxeHkY6"}; // mainnet P2PKH of the key above
    const std::string message{"Trust no one"};
    const std::string fdcx_signature{"IOWMu4iJ/eGDJr4dHKsoP1NneFubB+bhBCZbr9VeoziHADkaYn+yE7tp7Vu8vjn9ySNTIKkx4Qo6UF7FR66/2FI="};
    const std::string bitcoin_signature{"IPojfrX2dfPnH26UegfbGQQLrdK844DlHq5157/P6h57WyuS/Qsl+h/WSVGDF4MUi4rWSswW38oimDYfNNUBUOk="}; // util_tests

    CKey privkey;
    privkey.Set(privkey_bytes.begin(), privkey_bytes.end(), /*fCompressedIn=*/true);
    BOOST_REQUIRE(privkey.IsValid());

    std::string signature;
    BOOST_REQUIRE(MessageSign(privkey, message, signature));
    BOOST_CHECK_EQUAL(signature, fdcx_signature);

    BOOST_CHECK_EQUAL(MessageVerify(address, fdcx_signature, message), MessageVerificationResult::OK);
    BOOST_CHECK_EQUAL(MessageVerify(address, bitcoin_signature, message), MessageVerificationResult::ERR_NOT_SIGNED);
}

BOOST_AUTO_TEST_CASE(fdcx_genesis)
{
    const auto test_params = CreateChainParams(*m_node.args, ChainType::TESTNET);
    const CBlock& test_genesis = test_params->GenesisBlock();
    BOOST_CHECK_EQUAL(test_genesis.GetHash().ToString(), "bcaff5c768de17bbe84be0559143324eff609268519dca3e0bf934b870006583");
    BOOST_CHECK_EQUAL(test_genesis.nTime, 1795336056U);
    BOOST_CHECK(CheckProofOfWork(test_genesis.GetPoWHash(), test_genesis.nBits, test_params->GetConsensus()));

    const auto reg_params = CreateChainParams(*m_node.args, ChainType::REGTEST);
    const CBlock& reg_genesis = reg_params->GenesisBlock();
    BOOST_CHECK_EQUAL(reg_genesis.GetHash().ToString(), "31c66469e9ff657e736aeedfeaf172e98625bb70112e399cb72853b2f7dd4b46");
    BOOST_CHECK(CheckProofOfWork(reg_genesis.GetPoWHash(), reg_genesis.nBits, reg_params->GetConsensus()));

    const auto main_params = CreateChainParams(*m_node.args, ChainType::MAIN);
    const CBlock& main_genesis = main_params->GenesisBlock();
    BOOST_CHECK_EQUAL(main_genesis.GetHash().ToString(), "6506e8ca71fe082c25d54137a2fe804abe2212a03d99ab3cb7ef1963fcc18243");
    BOOST_CHECK_EQUAL(main_genesis.nTime, 1796580000U);
    BOOST_CHECK_EQUAL(main_genesis.vtx[0]->vout[0].nValue, 0);                 // no premine
    BOOST_CHECK(main_genesis.vtx[0]->vout[0].scriptPubKey.IsUnspendable());  // OP_RETURN
    BOOST_CHECK(CheckProofOfWork(main_genesis.GetPoWHash(), main_genesis.nBits, main_params->GetConsensus()));
}

BOOST_AUTO_TEST_CASE(fdcx_difficulty_floor_and_start)
{
    const auto main_params = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto& main_consensus = main_params->GetConsensus();
    BOOST_CHECK_EQUAL(UintToArith256(main_consensus.powLimit).GetCompact(), 0x1e00ffffU); // difficulty 1/256
    BOOST_CHECK_EQUAL(main_consensus.nASERTStartBits, 0x1d00ffffU);                       // difficulty 1
    BOOST_CHECK_EQUAL(main_consensus.nASERTHalfLife, 288 * 60);
    BOOST_CHECK_EQUAL(main_consensus.nPowTargetSpacing, 60);
    BOOST_CHECK(!main_consensus.fPowAllowMinDifficultyBlocks);

    const auto test_params = CreateChainParams(*m_node.args, ChainType::TESTNET);
    const auto& test_consensus = test_params->GetConsensus();
    BOOST_CHECK_EQUAL(test_consensus.nASERTStartBits, 0x1d03fffcU); // difficulty 1/4
    BOOST_CHECK_EQUAL(test_consensus.nASERTHalfLife, 288 * 60);
    BOOST_CHECK(test_consensus.fPowAllowMinDifficultyBlocks);
}

BOOST_AUTO_TEST_CASE(fdcx_asert_formula)
{
    const auto params = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto& consensus = params->GetConsensus();
    const arith_uint256 pow_limit = UintToArith256(consensus.powLimit);
    const int64_t spacing = consensus.nPowTargetSpacing;
    const int64_t half_life = consensus.nASERTHalfLife;

    arith_uint256 ref;
    ref.SetCompact(0x1d00ffff);
    const int64_t height_diff = 1000;
    const int64_t on_time = spacing * (height_diff + 1); // time from the anchor's parent

    // on schedule the target stays, one half-life behind it doubles, one ahead it halves
    BOOST_CHECK(CalculateASERT(ref, spacing, on_time, height_diff, pow_limit, half_life) == ref);
    BOOST_CHECK(CalculateASERT(ref, spacing, on_time + half_life, height_diff, pow_limit, half_life) == (ref << 1));
    BOOST_CHECK(CalculateASERT(ref, spacing, on_time - half_life, height_diff, pow_limit, half_life) == (ref >> 1));

    // far behind it stops at the floor, far ahead it never reaches 0
    BOOST_CHECK(CalculateASERT(ref, spacing, on_time + 1000 * half_life, height_diff, pow_limit, half_life) == pow_limit);
    BOOST_CHECK(CalculateASERT(ref, spacing, on_time - 1000 * half_life, height_diff, pow_limit, half_life) == arith_uint256{1});
}

BOOST_AUTO_TEST_CASE(fdcx_asert_mainnet_chain)
{
    const auto params = CreateChainParams(*m_node.args, ChainType::MAIN);
    const auto& consensus = params->GetConsensus();
    const uint32_t genesis_time = 1800000000;
    const uint32_t start_bits = consensus.nASERTStartBits;
    const uint32_t step = static_cast<uint32_t>(consensus.nPowTargetSpacing);
    const uint32_t half_life = static_cast<uint32_t>(consensus.nASERTHalfLife);

    std::vector<CBlockIndex> blocks(101);
    MakeChain(blocks, genesis_time, consensus.nPowTargetSpacing, 0x1e00ffff, start_bits);
    CBlockHeader next;

    // block 1 starts at nASERTStartBits, not at the genesis bits
    next.nTime = blocks[0].nTime + step;
    BOOST_CHECK_EQUAL(GetNextWorkRequired(&blocks[0], &next, consensus), start_bits);

    // a chain on schedule keeps the start target
    next.nTime = blocks[100].nTime + step;
    BOOST_CHECK_EQUAL(GetNextWorkRequired(&blocks[100], &next, consensus), start_bits);

    // the timestamp of block 1 does not move the schedule, it counts from the genesis
    blocks[1].nTime = genesis_time + 1;
    BOOST_CHECK_EQUAL(GetNextWorkRequired(&blocks[100], &next, consensus), start_bits);

    // one half-life behind schedule: the target doubles, and that step is allowed
    blocks[100].nTime += half_life;
    arith_uint256 doubled;
    doubled.SetCompact(start_bits);
    doubled <<= 1;
    BOOST_CHECK_EQUAL(GetNextWorkRequired(&blocks[100], &next, consensus), doubled.GetCompact());
    BOOST_CHECK(PermittedDifficultyTransition(consensus, 101, start_bits, doubled.GetCompact()));
}

BOOST_AUTO_TEST_CASE(fdcx_asert_testnet_rules)
{
    const auto params = CreateChainParams(*m_node.args, ChainType::TESTNET);
    const auto& consensus = params->GetConsensus();
    const arith_uint256 pow_limit = UintToArith256(consensus.powLimit);
    const int64_t spacing = consensus.nPowTargetSpacing;
    const uint32_t step = static_cast<uint32_t>(spacing);
    const uint32_t genesis_time = 1800000000;
    const uint32_t start_bits = consensus.nASERTStartBits;

    std::vector<CBlockIndex> blocks(3);
    MakeChain(blocks, genesis_time, spacing, pow_limit.GetCompact(), start_bits);
    CBlockHeader next;

    // block 1 hours after the genesis still gets the start target, the min-difficulty rule does not touch it
    next.nTime = genesis_time + 10 * 3600;
    BOOST_CHECK_EQUAL(GetNextWorkRequired(&blocks[0], &next, consensus), start_bits);

    // a later block more than two spacings after the one before may be mined at the limit
    blocks[1].nTime = genesis_time + 10 * 3600;
    next.nTime = blocks[1].nTime + 3 * step;
    BOOST_CHECK_EQUAL(GetNextWorkRequired(&blocks[1], &next, consensus), pow_limit.GetCompact());

    // the block after such a limit block follows ASERT from the anchor (block 1), not from the limit block
    blocks[2].nTime = blocks[1].nTime + 3 * step;
    blocks[2].nBits = pow_limit.GetCompact();
    next.nTime = blocks[2].nTime + step;
    arith_uint256 start;
    start.SetCompact(start_bits);
    const unsigned int expected = CalculateASERT(start, spacing, blocks[2].nTime - genesis_time, 1, pow_limit, consensus.nASERTHalfLife).GetCompact();
    BOOST_CHECK_EQUAL(GetNextWorkRequired(&blocks[2], &next, consensus), expected);
    BOOST_CHECK(expected != pow_limit.GetCompact());
}

BOOST_AUTO_TEST_CASE(fdcx_readblock_pow_once)
{
    // a block read from own disk with its expected hash is not hashed with FDCXHash again, without one it is
    node::KernelNotifications notifications{Assert(m_node.shutdown_request), m_node.exit_status, *Assert(m_node.warnings)};
    node::BlockManager::Options blockman_opts{
        .chainparams = Params(),
        .blocks_dir = m_args.GetBlocksDirPath(),
        .notifications = notifications,
        .block_tree_db_params = DBParams{
            .path = m_args.GetDataDirNet() / "blocks" / "index",
            .cache_bytes = 0,
        },
    };
    node::BlockManager blockman{*Assert(m_node.shutdown_signal), blockman_opts};

    CBlock block; // header of zeros: its proof of work fails
    block.nVersion = 1;

    LOCK(::cs_main);
    const FlatFilePos pos{blockman.WriteBlock(block, /*nHeight=*/1)};
    CBlock read_block;
    BOOST_CHECK(blockman.ReadBlock(read_block, pos, block.GetHash()));
    BOOST_CHECK(read_block.GetHash() == block.GetHash());
    BOOST_CHECK(!blockman.ReadBlock(read_block, pos, {}));
    BOOST_CHECK(!blockman.ReadBlock(read_block, pos, uint256::ONE));
}

BOOST_AUTO_TEST_SUITE_END()
