///////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2014-2026 libbitcoin-database developers (see COPYING).
//
//        GENERATED SOURCE CODE, DO NOT EDIT EXCEPT EXPERIMENTALLY
//
///////////////////////////////////////////////////////////////////////////////
#ifndef LIBBITCOIN_DATABASE_HPP
#define LIBBITCOIN_DATABASE_HPP

/**
 * API Users: Include only this header. Direct use of other headers is fragile
 * and unsupported as header organization is subject to change.
 *
 * Maintainers: Do not include this header internal to this library.
 */

#include <bitcoin/system.hpp>
#include <bitcoin/database/define.hpp>
#include <bitcoin/database/error.hpp>
#include <bitcoin/database/preprocessor.hpp>
#include <bitcoin/database/query.hpp>
#include <bitcoin/database/settings.hpp>
#include <bitcoin/database/store.hpp>
#include <bitcoin/database/version.hpp>
#include <bitcoin/database/file/advice.hpp>
#include <bitcoin/database/file/file.hpp>
#include <bitcoin/database/file/rotator.hpp>
#include <bitcoin/database/file/utilities.hpp>
#include <bitcoin/database/locks/file_lock.hpp>
#include <bitcoin/database/locks/flush_lock.hpp>
#include <bitcoin/database/locks/interprocess_lock.hpp>
#include <bitcoin/database/locks/locks.hpp>
#include <bitcoin/database/memory/accessor.hpp>
#include <bitcoin/database/memory/finalizer.hpp>
#include <bitcoin/database/memory/memory.hpp>
#include <bitcoin/database/memory/mman.hpp>
#include <bitcoin/database/memory/mmap.hpp>
#include <bitcoin/database/memory/mmaps.hpp>
#include <bitcoin/database/memory/mstage.hpp>
#include <bitcoin/database/memory/reader.hpp>
#include <bitcoin/database/memory/release.hpp>
#include <bitcoin/database/memory/settings.hpp>
#include <bitcoin/database/memory/streamers.hpp>
#include <bitcoin/database/memory/utilities.hpp>
#include <bitcoin/database/memory/interfaces/storage.hpp>
#include <bitcoin/database/primitives/arrayhead.hpp>
#include <bitcoin/database/primitives/arraymap.hpp>
#include <bitcoin/database/primitives/arraymaps.hpp>
#include <bitcoin/database/primitives/body.hpp>
#include <bitcoin/database/primitives/column.hpp>
#include <bitcoin/database/primitives/hashhead.hpp>
#include <bitcoin/database/primitives/hashmap.hpp>
#include <bitcoin/database/primitives/hashmaps.hpp>
#include <bitcoin/database/primitives/headmap.hpp>
#include <bitcoin/database/primitives/headmaps.hpp>
#include <bitcoin/database/primitives/iterator.hpp>
#include <bitcoin/database/primitives/keys.hpp>
#include <bitcoin/database/primitives/linkage.hpp>
#include <bitcoin/database/primitives/nohead.hpp>
#include <bitcoin/database/primitives/nomap.hpp>
#include <bitcoin/database/primitives/nomaps.hpp>
#include <bitcoin/database/primitives/primitives.hpp>
#include <bitcoin/database/query/rig_pool.hpp>
#include <bitcoin/database/query/tx_pool.hpp>
#include <bitcoin/database/tables/context.hpp>
#include <bitcoin/database/tables/envelope.hpp>
#include <bitcoin/database/tables/event.hpp>
#include <bitcoin/database/tables/names.hpp>
#include <bitcoin/database/tables/schema.hpp>
#include <bitcoin/database/tables/table.hpp>
#include <bitcoin/database/tables/tables.hpp>
#include <bitcoin/database/tables/archives/header.hpp>
#include <bitcoin/database/tables/archives/input.hpp>
#include <bitcoin/database/tables/archives/ins.hpp>
#include <bitcoin/database/tables/archives/output.hpp>
#include <bitcoin/database/tables/archives/outs.hpp>
#include <bitcoin/database/tables/archives/transaction.hpp>
#include <bitcoin/database/tables/archives/txs.hpp>
#include <bitcoin/database/tables/caches/ecdsa.hpp>
#include <bitcoin/database/tables/caches/envelope.hpp>
#include <bitcoin/database/tables/caches/pool.hpp>
#include <bitcoin/database/tables/caches/prevalid.hpp>
#include <bitcoin/database/tables/caches/prevout.hpp>
#include <bitcoin/database/tables/caches/rig.hpp>
#include <bitcoin/database/tables/caches/schnorr.hpp>
#include <bitcoin/database/tables/caches/silent.hpp>
#include <bitcoin/database/tables/caches/spends.hpp>
#include <bitcoin/database/tables/indexes/duplicate.hpp>
#include <bitcoin/database/tables/indexes/height.hpp>
#include <bitcoin/database/tables/indexes/scan.hpp>
#include <bitcoin/database/tables/indexes/state.hpp>
#include <bitcoin/database/tables/indexes/strong.hpp>
#include <bitcoin/database/tables/indexes/wtxid.hpp>
#include <bitcoin/database/tables/optionals/address.hpp>
#include <bitcoin/database/tables/optionals/filter_bk.hpp>
#include <bitcoin/database/tables/optionals/filter_tx.hpp>
#include <bitcoin/database/types/association.hpp>
#include <bitcoin/database/types/associations.hpp>
#include <bitcoin/database/types/block_amounts.hpp>
#include <bitcoin/database/types/block_state.hpp>
#include <bitcoin/database/types/constants.hpp>
#include <bitcoin/database/types/difference_set.hpp>
#include <bitcoin/database/types/fee_rate.hpp>
#include <bitcoin/database/types/header_state.hpp>
#include <bitcoin/database/types/history.hpp>
#include <bitcoin/database/types/multisig_view.hpp>
#include <bitcoin/database/types/point_set.hpp>
#include <bitcoin/database/types/pooled_block.hpp>
#include <bitcoin/database/types/pooled_tx.hpp>
#include <bitcoin/database/types/position.hpp>
#include <bitcoin/database/types/span.hpp>
#include <bitcoin/database/types/touch.hpp>
#include <bitcoin/database/types/type.hpp>
#include <bitcoin/database/types/types.hpp>
#include <bitcoin/database/types/unspent_coin.hpp>
#include <bitcoin/database/types/unspent_output.hpp>
#include <bitcoin/database/types/unspent_totals.hpp>
#include <bitcoin/database/types/wire.hpp>
#include <bitcoin/database/unspent/unspent.hpp>
#include <bitcoin/database/unspent/unspent_counter.hpp>
#include <bitcoin/database/unspent/unspent_matcher.hpp>
#include <bitcoin/database/unspent/unspent_muhash.hpp>
#include <bitcoin/database/unspent/unspent_reader.hpp>
#include <bitcoin/database/unspent/unspent_scanner.hpp>
#include <bitcoin/database/unspent/unspent_serial.hpp>
#include <bitcoin/database/unspent/unspent_spans.hpp>
#include <bitcoin/database/unspent/unspent_writer.hpp>

#endif
