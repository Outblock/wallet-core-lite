// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

use crate::blockchain_type::BlockchainType;
use crate::coin_context::CoinRegistryContext;
use crate::coin_type::CoinType;
use crate::error::{RegistryError, RegistryResult};
use crate::registry::get_coin_item;
use tw_bitcoin::entry::BitcoinEntry;
use tw_coin_entry::coin_entry_ext::CoinEntryExt;
use tw_ethereum::entry::EthereumEntry;
use tw_evm::evm_entry::EvmEntryExt;
use tw_solana::entry::SolanaEntry;

pub type CoinEntryExtStaticRef = &'static dyn CoinEntryExt;
pub type EvmEntryExtStaticRef = &'static dyn EvmEntryExt;

// start_of_blockchain_entries - USED TO GENERATE CODE
const BITCOIN: BitcoinEntry = BitcoinEntry;
const ETHEREUM: EthereumEntry = EthereumEntry;
const SOLANA: SolanaEntry = SolanaEntry;
// end_of_blockchain_entries - USED TO GENERATE CODE

pub fn blockchain_dispatcher(blockchain: BlockchainType) -> RegistryResult<CoinEntryExtStaticRef> {
    match blockchain {
        // start_of_blockchain_dispatcher - USED TO GENERATE CODE
        BlockchainType::Bitcoin => Ok(&BITCOIN),
        BlockchainType::Ethereum => Ok(&ETHEREUM),
        BlockchainType::Solana => Ok(&SOLANA),
        // end_of_blockchain_dispatcher - USED TO GENERATE CODE
        _ => Err(RegistryError::Unsupported),
    }
}

pub fn coin_dispatcher(
    coin: CoinType,
) -> RegistryResult<(CoinRegistryContext, CoinEntryExtStaticRef)> {
    let item = get_coin_item(coin)?;
    let coin_entry = blockchain_dispatcher(item.blockchain)?;
    let coin_context = CoinRegistryContext::with_coin_item(item);
    Ok((coin_context, coin_entry))
}

pub fn evm_dispatcher(coin: CoinType) -> RegistryResult<EvmEntryExtStaticRef> {
    let item = get_coin_item(coin)?;
    match item.blockchain {
        BlockchainType::Ethereum => Ok(&ETHEREUM),
        _ => Err(RegistryError::Unsupported),
    }
}
