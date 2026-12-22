// Copyright (c) 2026 The Aetheris Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "chainparams.h"
#include "consensus/consensus.h"
#include "consensus/params.h"
#include "key.h"
#include "keystore.h"
#include "net.h"
#include "policy/policy.h"
#include "script/interpreter.h"
#include "script/ismine.h"
#include "script/script_error.h"
#include "script/sign.h"
#include "script/standard.h"
#include "test/test_bitcoin.h"
#include "uint256.h"

#include <limits>
#include <vector>

#include <boost/test/unit_test.hpp>

BOOST_FIXTURE_TEST_SUITE(aetheris_v133_tests, BasicTestingSetup)

BOOST_AUTO_TEST_CASE(v4_fork_scaffolding_and_checkpoints)
{
    SelectParams(CBaseChainParams::MAIN);
    const Consensus::Params& consensus = Params().GetConsensus();

    // Live mainnet compatibility: v4 fork must remain inactive until explicitly scheduled
    BOOST_CHECK_EQUAL(consensus.nV4ForkHeight, std::numeric_limits<int>::max());
    BOOST_CHECK(!consensus.IsV4ForkActive(0));
    BOOST_CHECK(!consensus.IsV4ForkActive(80000));
    BOOST_CHECK(!consensus.IsV4ForkActive(1000000));
    BOOST_CHECK_EQUAL(consensus.nV4ForkId, DEFAULT_AETHERIS_FORKID);

    // Scheduled fork activation check on a scratch copy
    Consensus::Params customConsensus = consensus;
    customConsensus.nV4ForkHeight = 100000;
    BOOST_CHECK(!customConsensus.IsV4ForkActive(99999));
    BOOST_CHECK(customConsensus.IsV4ForkActive(100000));
    BOOST_CHECK(customConsensus.IsV4ForkActive(150000));

    // Verified mainnet checkpoints through block 79,000
    const MapCheckpoints& checkpoints = Params().Checkpoints().mapCheckpoints;
    BOOST_CHECK(checkpoints.count(10000) == 1);
    BOOST_CHECK(checkpoints.at(10000) == uint256S("0x52527707a04f75e9a93ad51d42f1abda495c8911eb58765c4782f899e69b8ee0"));
    BOOST_CHECK(checkpoints.count(30000) == 1);
    BOOST_CHECK(checkpoints.at(30000) == uint256S("0x23f63128483ba9230ef9ecc05c78a98a57e32bab45d76520eb88c5fd02cbcddc"));
    BOOST_CHECK(checkpoints.count(50000) == 1);
    BOOST_CHECK(checkpoints.at(50000) == uint256S("0xf5bba54eae79794dfebcab85383587a36dde336871577dce7780f23ee23167e0"));
    BOOST_CHECK(checkpoints.count(75000) == 1);
    BOOST_CHECK(checkpoints.at(75000) == uint256S("0x8962b3cda5a80e3e4122825f9848086f60711223864e3a999c49d0067a1e21cb"));
    BOOST_CHECK(checkpoints.count(79000) == 1);
    BOOST_CHECK(checkpoints.at(79000) == uint256S("0x04d308bd5de52d8c010155a16c47b3a9b49ec9889a47dbba36ccf42edeeeffec"));
}

BOOST_AUTO_TEST_CASE(sighash_forkid_replay_protection)
{
    CMutableTransaction tx;
    tx.nVersion = 1;
    tx.vin.resize(1);
    tx.vin[0].prevout.hash = uint256S("0x1111111111111111111111111111111111111111111111111111111111111111");
    tx.vin[0].prevout.n = 0;
    tx.vout.resize(1);
    tx.vout[0].nValue = 50 * COIN;
    tx.vout[0].scriptPubKey = CScript() << OP_TRUE;

    CKey key;
    key.MakeNewKey(true);
    CScript scriptCode = GetScriptForDestination(key.GetPubKey().GetID());

    uint256 hashLegacy = SignatureHash(scriptCode, tx, 0, SIGHASH_ALL, 50 * COIN);
    uint256 hashForkDefault = SignatureHash(scriptCode, tx, 0, SIGHASH_ALL | SIGHASH_FORKID, 50 * COIN, NULL, DEFAULT_AETHERIS_FORKID);
    uint256 hashForkOther = SignatureHash(scriptCode, tx, 0, SIGHASH_ALL | SIGHASH_FORKID, 50 * COIN, NULL, 0x123456U);
    uint256 hashDiffAmount = SignatureHash(scriptCode, tx, 0, SIGHASH_ALL | SIGHASH_FORKID, 25 * COIN, NULL, DEFAULT_AETHERIS_FORKID);

    BOOST_CHECK(hashLegacy != hashForkDefault);
    BOOST_CHECK(hashForkDefault != hashForkOther);
    BOOST_CHECK(hashForkDefault != hashDiffAmount);

    // Valid minimal low-S DER signature encodings with and without SIGHASH_FORKID
    std::vector<unsigned char> vchSigLegacy = {0x30, 0x06, 0x02, 0x01, 0x01, 0x02, 0x01, 0x01, (unsigned char)SIGHASH_ALL};
    std::vector<unsigned char> vchSigForkId = {0x30, 0x06, 0x02, 0x01, 0x01, 0x02, 0x01, 0x01, (unsigned char)(SIGHASH_ALL | SIGHASH_FORKID)};

    ScriptError err = SCRIPT_ERR_OK;
    BOOST_CHECK(CheckSignatureEncoding(vchSigLegacy, SCRIPT_VERIFY_STRICTENC | SCRIPT_VERIFY_LOW_S, &err));
    BOOST_CHECK(!CheckSignatureEncoding(vchSigForkId, SCRIPT_VERIFY_STRICTENC | SCRIPT_VERIFY_LOW_S, &err));
    BOOST_CHECK_EQUAL(err, SCRIPT_ERR_ILLEGAL_FORKID);

    err = SCRIPT_ERR_OK;
    unsigned int v4Flags = SCRIPT_VERIFY_STRICTENC | SCRIPT_VERIFY_LOW_S | SCRIPT_VERIFY_ENABLE_SIGHASH_FORKID;
    BOOST_CHECK(!CheckSignatureEncoding(vchSigLegacy, v4Flags, &err));
    BOOST_CHECK_EQUAL(err, SCRIPT_ERR_MUST_USE_FORKID);
    BOOST_CHECK(CheckSignatureEncoding(vchSigForkId, v4Flags, &err));
}

BOOST_AUTO_TEST_CASE(cltv_timelock_ismine_and_signing)
{
    CBasicKeyStore keystore;
    CKey key;
    key.MakeNewKey(true);
    BOOST_CHECK(keystore.AddKey(key));

    const int64_t lockTime = 1000;
    CScript innerP2PKH = GetScriptForDestination(key.GetPubKey().GetID());
    CScript redeemScript = CScript() << lockTime << OP_CHECKLOCKTIMEVERIFY << OP_DROP << OP_DUP << OP_HASH160
                                     << ToByteVector(key.GetPubKey().GetID()) << OP_EQUALVERIFY << OP_CHECKSIG;
    BOOST_CHECK(keystore.AddCScript(redeemScript));

    CScript trailing;
    BOOST_CHECK(MatchTimelockPrefix(redeemScript, trailing));
    BOOST_CHECK(trailing == innerP2PKH);

    CScript scriptPubKey = GetScriptForDestination(CScriptID(redeemScript));
    BOOST_CHECK_EQUAL(IsMine(keystore, scriptPubKey), ISMINE_SPENDABLE);

    // Build and sign a valid spending transaction with satisfied locktime
    CMutableTransaction txSpend;
    txSpend.nVersion = 1;
    txSpend.nLockTime = lockTime;
    txSpend.vin.resize(1);
    txSpend.vin[0].prevout.hash = uint256S("0x2222222222222222222222222222222222222222222222222222222222222222");
    txSpend.vin[0].prevout.n = 0;
    txSpend.vin[0].nSequence = CTxIn::SEQUENCE_FINAL - 1;
    txSpend.vout.resize(1);
    txSpend.vout[0].nValue = 9 * COIN;
    txSpend.vout[0].scriptPubKey = innerP2PKH;

    SignatureData sigdata;
    BOOST_CHECK(ProduceSignature(MutableTransactionSignatureCreator(&keystore, &txSpend, 0, 10 * COIN), scriptPubKey, sigdata));
    UpdateTransaction(txSpend, 0, sigdata);

    ScriptError err = SCRIPT_ERR_OK;
    BOOST_CHECK(VerifyScript(txSpend.vin[0].scriptSig, scriptPubKey,
                             SCRIPT_VERIFY_P2SH | SCRIPT_VERIFY_CHECKLOCKTIMEVERIFY,
                             MutableTransactionSignatureChecker(&txSpend, 0, 10 * COIN), &err));

    // Unsatisfied locktime must fail both ProduceSignature and VerifyScript
    CMutableTransaction txEarly = txSpend;
    txEarly.nLockTime = lockTime - 1;
    txEarly.vin[0].scriptSig.clear();
    SignatureData sigEarly;
    BOOST_CHECK(!ProduceSignature(MutableTransactionSignatureCreator(&keystore, &txEarly, 0, 10 * COIN), scriptPubKey, sigEarly));
    BOOST_CHECK(!VerifyScript(txSpend.vin[0].scriptSig, scriptPubKey,
                              SCRIPT_VERIFY_P2SH | SCRIPT_VERIFY_CHECKLOCKTIMEVERIFY,
                              MutableTransactionSignatureChecker(&txEarly, 0, 10 * COIN), &err));
}

BOOST_AUTO_TEST_CASE(p2p_tx_relay_rate_limit)
{
    struct in_addr s;
    s.s_addr = 0x0100000a;
    CAddress addr(CService(CNetAddr(s), Params().GetDefaultPort()), NODE_NONE);
    CNode peer(INVALID_SOCKET, addr, "", true);

    BOOST_CHECK(peer.AllowTxRelayRate(1000, 150, 300, true));
    BOOST_CHECK(peer.AllowTxRelayRate(1010, 150, 300, true));
    BOOST_CHECK(!peer.AllowTxRelayRate(1020, 1, 300, true));

    // TX message window is tracked independently from INV window
    BOOST_CHECK(peer.AllowTxRelayRate(1020, 300, 300, false));
    BOOST_CHECK(!peer.AllowTxRelayRate(1020, 1, 300, false));

    // Advancing 60 seconds resets the sliding window
    BOOST_CHECK(peer.AllowTxRelayRate(1061, 10, 300, true));
    BOOST_CHECK(peer.AllowTxRelayRate(1081, 10, 300, false));

    // Whitelisted peers bypass TX flood limiting
    peer.fWhitelisted = true;
    BOOST_CHECK(peer.AllowTxRelayRate(1081, 1000, 300, true));
}

BOOST_AUTO_TEST_SUITE_END()
