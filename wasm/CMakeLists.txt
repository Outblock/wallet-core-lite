# SPDX-License-Identifier: Apache-2.0
#
# Copyright © 2017 Trust Wallet.

file(GLOB wasm_sources src/*.cpp src/generated/*.cpp)
file(GLOB wasm_headers src/*.h src/generated/*.h)

# Exclude WASM bindings for removed chains
set(TW_WASM_EXCLUDED_BINDINGS
    Barz Biz BizPasskeySession
    Cardano CryptoBox CryptoBoxPublicKey CryptoBoxSecretKey
    Eip7702 FIOAccount FilecoinAddressConverter FilecoinAddressType
    FiroAddressType GroestlcoinAddress LiquidStaking NEARAccount
    NervosAddress StarkExMessageSigner StarkWare
    StellarMemoType StellarPassphrase StellarVersionByte
    TezosMessageSigner THORChainSwap TronMessageSigner
    WalletConnectRequest WebAuthnSolidity
)
foreach(binding ${TW_WASM_EXCLUDED_BINDINGS})
    list(FILTER wasm_sources EXCLUDE REGEX "generated/${binding}\\.cpp")
    list(FILTER wasm_headers EXCLUDE REGEX "generated/${binding}\\.h")
endforeach()

set(TARGET_NAME wallet-core)
set(CMAKE_EXECUTABLE_SUFFIX ".js")
add_executable(${TARGET_NAME} ${wasm_sources} ${wasm_headers})

target_link_libraries(${TARGET_NAME} TrustWalletCore)
target_include_directories(${TARGET_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/trezor-crypto/include)
target_compile_options(${TARGET_NAME} PRIVATE "-Wall")

set_target_properties(${TARGET_NAME}
        PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
)

# We use a set of COMPILE_FLAGS and LINK_FLAGS, see below links for more details.
# - https://emscripten.org/docs/optimizing/Optimizing-Code.html#how-to-optimize-code
# - https://github.com/emscripten-core/emscripten/blob/main/src/settings.js
# - https://emscripten.org/docs/porting/connecting_cpp_and_javascript/embind.html?highlight=lembind#embind

# STRICT: Emscripten 'strict' build mode, disables AUTO_NATIVE_LIBRARIES and AUTO_JS_LIBRARIES etc.
# ASSERTIONS: Enable runtime assertions.

# MODULARIZE=1: Emit generated JavaScript code wrapped in a function that returns a promise.
# ALLOW_MEMORY_GROWTH=1: Allowing allocating more memory from the system as necessary.
# DYNAMIC_EXECUTION=0: Do not emit eval() and new Function() in the generated JavaScript code.

# -O2: good old code optimization level for release.
# --bind: Link Embind library.
# --no-entry: Skip main entry point because it's built as a library.
# --closure 1: Enable Emscripten closure compiler to minimize generated JavaScript code size.

set_target_properties(${TARGET_NAME} 
        PROPERTIES 
        COMPILE_FLAGS "-Oz -sSTRICT -sUSE_BOOST_HEADERS=1 -flto"
        LINK_FLAGS "--bind --no-entry --closure 1 -Oz -flto -sSTRICT -sMODULARIZE=1 -sALLOW_MEMORY_GROWTH=1 -sDYNAMIC_EXECUTION=0 -sMALLOC=emmalloc -s EXPORTED_FUNCTIONS=['_setThrew']"
)
