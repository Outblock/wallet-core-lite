// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "Coin.h"

#include "CoinEntry.h"
#include <TrustWalletCore/TWCoinTypeConfiguration.h>
#include <TrustWalletCore/TWHRP.h>

#include <map>

// #coin-list# Includes for entry points for coin implementations
#include "Bitcoin/Entry.h"
#include "Ethereum/Entry.h"
#include "Solana/Entry.h"
// end_of_coin_includes_marker_do_not_modify

using namespace TW;
using namespace std;

// #coin-list# Global coin entry dispatcher entries
Bitcoin::Entry bitcoinDP;
Ethereum::Entry ethereumDP;
Solana::Entry solanaDP;
// end_of_coin_dipatcher_declarations_marker_do_not_modify

CoinEntry* coinDispatcher(TWCoinType coinType) {
    // switch is preferred instead of a data structure, due to initialization issues
    CoinEntry* entry = nullptr;
    const auto blockchain = TW::blockchain(coinType);
    switch (blockchain) {
        // #coin-list#
        case TWBlockchainBitcoin: entry = &bitcoinDP; break;
        case TWBlockchainEthereum: entry = &ethereumDP; break;
        case TWBlockchainSolana: entry = &solanaDP; break;
        // end_of_coin_dipatcher_switch_marker_do_not_modify

        default: entry = nullptr; break;
    }
    assert(entry != nullptr);
    return entry;
}

const Derivation CoinInfo::derivationByName(TWDerivation nameIn) const {
    if (nameIn == TWDerivationDefault && derivation.size() > 0) {
        return derivation[0];
    }
    for (auto deriv : derivation) {
        if (deriv.name == nameIn) {
            return deriv;
        }
    }
    return Derivation();
}

bool TW::validateAddress(TWCoinType coin, const string& address, const PrefixVariant& prefix) {
    // dispatch
    auto* dispatcher = coinDispatcher(coin);
    assert(dispatcher != nullptr);
    try {
        return dispatcher->validateAddress(coin, address, prefix);
    } catch (...) {
        return false;
    }
}

bool TW::validateAddress(TWCoinType coin, const std::string& string) {
    const auto* hrp = stringForHRP(TW::hrp(coin));
    auto p2pkh = TW::p2pkhPrefix(coin);
    auto p2sh = TW::p2shPrefix(coin);

    // dispatch
    auto* dispatcher = coinDispatcher(coin);
    assert(dispatcher != nullptr);

    try {
        bool isValid = false;
        // First check HRP.
        if (hrp != nullptr && !std::string(hrp).empty()) {
            isValid = dispatcher->validateAddress(coin, string, Bech32Prefix(hrp));
        }
        // Then check UTXO
        if ((p2pkh != 0 || p2sh != 0) && !isValid) {
            return isValid || dispatcher->validateAddress(coin, string, Base58Prefix{.p2pkh = p2pkh, .p2sh = p2sh});
        }
        // Then check normal
        if (!isValid) {
            isValid = dispatcher->validateAddress(coin, string, std::monostate());
        }
        return isValid;
    } catch (...) {
        return false;
    }
}

namespace TW::internal {
    inline std::string normalizeAddress(TWCoinType coin, const string& address) {
        // dispatch
        auto* dispatcher = coinDispatcher(coin);
        assert(dispatcher != nullptr);
        return dispatcher->normalizeAddress(coin, address);
    }
} // namespace TW::internal

std::string TW::normalizeAddress(TWCoinType coin, const string& address) {;
    if (!TW::validateAddress(coin, address)) {
        // invalid address, not normalizing
        return "";
    }

    return internal::normalizeAddress(coin, address);
}

std::string TW::normalizeAddress(TWCoinType coin, const std::string& address, const PrefixVariant& prefix) {
    if (!TW::validateAddress(coin, address, prefix)) {
        // invalid address, not normalizing
        return "";
    }

    return internal::normalizeAddress(coin, address);
}

std::string TW::deriveAddress(TWCoinType coin, const PrivateKey& privateKey) {
    return TW::deriveAddress(coin, privateKey, TWDerivationDefault);
}

std::string TW::deriveAddress(TWCoinType coin, const PrivateKey& privateKey, TWDerivation derivation) {
    auto keyType = TW::publicKeyType(coin);
    return TW::deriveAddress(coin, privateKey.getPublicKey(keyType), derivation);
}

std::string TW::deriveAddress(TWCoinType coin, const PublicKey& publicKey, TWDerivation derivation, const PrefixVariant& addressPrefix) {
    auto const* dispatcher = coinDispatcher(coin);
    assert(dispatcher != nullptr);
    return dispatcher->deriveAddress(coin, publicKey, derivation, addressPrefix);
}

PrivateKey TW::decodePrivateKey(TWCoinType coin, const std::string& privateKey) {
    auto const* dispatcher = coinDispatcher(coin);
    assert(dispatcher != nullptr);
    return dispatcher->decodePrivateKey(coin, privateKey);
}

Data TW::addressToData(TWCoinType coin, const std::string& address) {
    const auto* dispatcher = coinDispatcher(coin);
    assert(dispatcher != nullptr);
    return dispatcher->addressToData(coin, address);
}

void TW::anyCoinSign(TWCoinType coinType, const Data& dataIn, Data& dataOut) {
    auto* dispatcher = coinDispatcher(coinType);
    assert(dispatcher != nullptr);
    dispatcher->sign(coinType, dataIn, dataOut);
}

std::string TW::anySignJSON(TWCoinType coinType, const std::string& json, const Data& key) {
    auto* dispatcher = coinDispatcher(coinType);
    assert(dispatcher != nullptr);
    return dispatcher->signJSON(coinType, json, key);
}

bool TW::supportsJSONSigning(TWCoinType coinType) {
    auto* dispatcher = coinDispatcher(coinType);
    assert(dispatcher != nullptr);
    return dispatcher->supportsJSONSigning();
}

void TW::anyCoinPlan(TWCoinType coinType, const Data& dataIn, Data& dataOut) {
    auto* dispatcher = coinDispatcher(coinType);
    assert(dispatcher != nullptr);
    dispatcher->plan(coinType, dataIn, dataOut);
}

Data TW::anyCoinPreImageHashes(TWCoinType coinType, const Data& txInputData) {
    auto* dispatcher = coinDispatcher(coinType);
    assert(dispatcher != nullptr);
    return dispatcher->preImageHashes(coinType, txInputData);
}

void TW::anyCoinCompileWithSignatures(TWCoinType coinType, const Data& txInputData, const std::vector<Data>& signatures, const std::vector<PublicKey>& publicKeys, Data& txOutputOut) {
    auto* dispatcher = coinDispatcher(coinType);
    assert(dispatcher != nullptr);
    dispatcher->compile(coinType, txInputData, signatures, publicKeys, txOutputOut);
}

// Coin info accessors

extern const CoinInfo getCoinInfo(TWCoinType coin); // in generated CoinInfoData.cpp file

TWBlockchain TW::blockchain(TWCoinType coin) {
    return getCoinInfo(coin).blockchain;
}

TWPurpose TW::purpose(TWCoinType coin) {
    return getCoinInfo(coin).purpose;
}

TWCurve TW::curve(TWCoinType coin) {
    return getCoinInfo(coin).curve;
}

TWHDVersion TW::xpubVersion(TWCoinType coin) {
    return getCoinInfo(coin).defaultDerivation().xpubVersion;
}

TWHDVersion TW::xprvVersion(TWCoinType coin) {
    return getCoinInfo(coin).defaultDerivation().xprvVersion;
}

TWHDVersion TW::xpubVersionDerivation(TWCoinType coin, TWDerivation derivation) {
    return getCoinInfo(coin).derivationByName(derivation).xpubVersion;
}

TWHDVersion TW::xprvVersionDerivation(TWCoinType coin, TWDerivation derivation) {
    return getCoinInfo(coin).derivationByName(derivation).xprvVersion;
}

DerivationPath TW::derivationPath(TWCoinType coin) {
    return DerivationPath(getCoinInfo(coin).defaultDerivation().path);
}

DerivationPath TW::derivationPath(TWCoinType coin, TWDerivation derivation) {
    return DerivationPath(getCoinInfo(coin).derivationByName(derivation).path);
}

const char* TW::derivationName(TWCoinType coin, TWDerivation derivation) {
    return getCoinInfo(coin).derivationByName(derivation).nameString;
}

enum TWPublicKeyType TW::publicKeyType(TWCoinType coin) {
    return getCoinInfo(coin).publicKeyType;
}

TW::byte TW::staticPrefix(TWCoinType coin) {
    return getCoinInfo(coin).staticPrefix;
}

TW::byte TW::p2pkhPrefix(TWCoinType coin) {
    return getCoinInfo(coin).p2pkhPrefix;
}

TW::byte TW::p2shPrefix(TWCoinType coin) {
    return getCoinInfo(coin).p2shPrefix;
}

enum TWHRP TW::hrp(TWCoinType coin) {
    return getCoinInfo(coin).hrp;
}

const char* TW::chainId(TWCoinType coin) {
    return getCoinInfo(coin).chainId;
}

Hash::Hasher TW::publicKeyHasher(TWCoinType coin) {
    return getCoinInfo(coin).publicKeyHasher;
}

Hash::Hasher TW::base58Hasher(TWCoinType coin) {
    return getCoinInfo(coin).base58Hasher;
}

Hash::Hasher TW::addressHasher(TWCoinType coin) {
    return getCoinInfo(coin).addressHasher;
}

uint32_t TW::slip44Id(TWCoinType coin) {
    return getCoinInfo(coin).slip44;
}

std::uint32_t TW::ss58Prefix(TWCoinType coin) {
    return getCoinInfo(coin).ss58Prefix;
}

TWString* _Nullable TWCoinTypeConfigurationGetSymbol(enum TWCoinType coin) {
    return TWStringCreateWithUTF8Bytes(getCoinInfo(coin).symbol);
}

int TWCoinTypeConfigurationGetDecimals(enum TWCoinType coin) {
    return getCoinInfo(coin).decimals;
}

TWString* _Nullable TWCoinTypeConfigurationGetTransactionURL(enum TWCoinType coin, TWString* _Nonnull transactionID) {
    std::string txId = TWStringUTF8Bytes(transactionID);
    std::string url = getCoinInfo(coin).explorerTransactionUrl + txId;
    return TWStringCreateWithUTF8Bytes(url.c_str());
}

TWString* _Nullable TWCoinTypeConfigurationGetAccountURL(enum TWCoinType coin, TWString* _Nonnull accountID) {
    std::string accId = TWStringUTF8Bytes(accountID);
    std::string url = getCoinInfo(coin).explorerAccountUrl + accId;
    return TWStringCreateWithUTF8Bytes(url.c_str());
}

TWString* _Nonnull TWCoinTypeConfigurationGetID(enum TWCoinType coin) {
    return TWStringCreateWithUTF8Bytes(getCoinInfo(coin).id);
}

TWString* _Nonnull TWCoinTypeConfigurationGetName(enum TWCoinType coin) {
    return TWStringCreateWithUTF8Bytes(getCoinInfo(coin).name);
}
