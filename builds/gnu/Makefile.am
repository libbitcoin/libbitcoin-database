###############################################################################
#  Copyright (c) 2014-2026 libbitcoin-database developers (see COPYING).
#
#         GENERATED SOURCE CODE, DO NOT EDIT EXCEPT EXPERIMENTALLY
#
###############################################################################

# Automake settings.
#==============================================================================
# Look for macros in the 'm4' subdirectory.
#------------------------------------------------------------------------------
ACLOCAL_AMFLAGS = -I m4

# Distribute data.
#==============================================================================
# files => ${pkgconfigdir}
#------------------------------------------------------------------------------
pkgconfig_DATA = \
    libbitcoin-database.pc

# files => ${docdir}
#------------------------------------------------------------------------------
doc_DATA = \
    AUTHORS \
    ../../COPYING \
    ChangeLog \
    INSTALL \
    NEWS \
    README

# Libraries.
#==============================================================================
# Target library 'src/libbitcoin-database.la'
#------------------------------------------------------------------------------
lib_LTLIBRARIES = src/libbitcoin-database.la

src_libbitcoin_database_la_LIBS = src/libbitcoin-database.la

src_libbitcoin_database_la_CPPFLAGS = \
    -I${top_builddir}/include \
    -I${srcdir}/../../include \
    ${libbitcoin_system_BUILD_CPPFLAGS}

src_libbitcoin_database_la_LDFLAGS = \
    ${libbitcoin_system_LDFLAGS}

src_libbitcoin_database_la_LIBADD = \
    ${libbitcoin_system_LIBS}

src_libbitcoin_database_la_SOURCES = \
    ${srcdir}/../../src/define.cpp \
    ${srcdir}/../../src/error.cpp \
    ${srcdir}/../../src/settings.cpp \
    ${srcdir}/../../src/file/rotator.cpp \
    ${srcdir}/../../src/file/utilities.cpp \
    ${srcdir}/../../src/locks/file_lock.cpp \
    ${srcdir}/../../src/locks/flush_lock.cpp \
    ${srcdir}/../../src/locks/interprocess_lock.cpp \
    ${srcdir}/../../src/memory/mman.cpp \
    ${srcdir}/../../src/memory/mstage.cpp \
    ${srcdir}/../../src/memory/utilities.cpp \
    ${srcdir}/../../src/tables/envelope.cpp \
    ${srcdir}/../../src/types/history.cpp \
    ${srcdir}/../../src/types/multisig_view.cpp \
    ${srcdir}/../../src/types/unspent_output.cpp

nodist_src_libbitcoin_database_la_SOURCES = \
    src/version.cpp

src/version.cpp: FORCE
	@${MKDIR_P} src
	@commit=`git -C ${srcdir} rev-parse HEAD 2>/dev/null || echo unknown`; \
	height=`git -C ${srcdir} rev-list --count HEAD 2>/dev/null || echo 0`; \
	if git -C ${srcdir} status --porcelain 2>/dev/null | grep -q . ; then dirty=1; else dirty=0; fi; \
	sed -e "s|[@]LIBBITCOIN_VERSION_MAJOR[@]|${LIBBITCOIN_VERSION_MAJOR}|g" \
	    -e "s|[@]LIBBITCOIN_VERSION_MINOR[@]|${LIBBITCOIN_VERSION_MINOR}|g" \
	    -e "s|[@]LIBBITCOIN_VERSION_PATCH[@]|$$height|g" \
	    -e "s|[@]GIT_COMMIT_HASH[@]|$$commit|g" \
	    -e "s|[@]GIT_DIRTY[@]|$$dirty|g" \
	    ${srcdir}/../../src/version.cpp.in > $@.tmp; \
	if cmp -s $@.tmp $@; then rm -f $@.tmp; else mv -f $@.tmp $@; fi

FORCE:

include_bitcoindir = \
    ${includedir}/bitcoin

include_bitcoin_HEADERS = \
    ${srcdir}/../../include/bitcoin/database.hpp

include_bitcoin_databasedir = \
    ${includedir}/bitcoin/database

include_bitcoin_database_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/define.hpp \
    ${srcdir}/../../include/bitcoin/database/error.hpp \
    ${srcdir}/../../include/bitcoin/database/preprocessor.hpp \
    ${srcdir}/../../include/bitcoin/database/query.hpp \
    ${srcdir}/../../include/bitcoin/database/settings.hpp \
    ${srcdir}/../../include/bitcoin/database/store.hpp \
    include/bitcoin/database/version.hpp

include_bitcoin_database_filedir = \
    ${includedir}/bitcoin/database/file

include_bitcoin_database_file_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/file/advice.hpp \
    ${srcdir}/../../include/bitcoin/database/file/file.hpp \
    ${srcdir}/../../include/bitcoin/database/file/rotator.hpp \
    ${srcdir}/../../include/bitcoin/database/file/utilities.hpp

include_bitcoin_database_impl_memorydir = \
    ${includedir}/bitcoin/database/impl/memory

include_bitcoin_database_impl_memory_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap_body.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap_dispatch.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap_extent.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap_head.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap_native.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap_private.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap_staging.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/memory/mmap_storage.ipp

include_bitcoin_database_impl_primitivesdir = \
    ${includedir}/bitcoin/database/impl/primitives

include_bitcoin_database_impl_primitives_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/arrayhead.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/arraymap.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/arraymaps.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/body.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/hashhead.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/hashmap.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/hashmaps.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/headmap.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/headmaps.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/iterator.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/keys.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/linkage.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/nohead.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/nomap.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/primitives/nomaps.ipp

include_bitcoin_database_impl_querydir = \
    ${includedir}/bitcoin/database/impl/query

include_bitcoin_database_impl_query_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/query/amounts.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/confirmed.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/envelope_state.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/extent.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/fee_rate.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/filters.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/height.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/initialize.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/locator.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/merkle.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/properties_block.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/properties_tx.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/query.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/sequences.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/sizes.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/unspent.ipp

include_bitcoin_database_impl_query_addressdir = \
    ${includedir}/bitcoin/database/impl/query/address

include_bitcoin_database_impl_query_address_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/query/address/address_balance.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/address/address_history.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/address/address_outpoints.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/address/address_unspent.ipp

include_bitcoin_database_impl_query_archivedir = \
    ${includedir}/bitcoin/database/impl/query/archive

include_bitcoin_database_impl_query_archive_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/query/archive/chain_reader.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/archive/chain_writer.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/archive/wire_reader.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/archive/wire_writer.ipp

include_bitcoin_database_impl_query_batchdir = \
    ${includedir}/bitcoin/database/impl/query/batch

include_bitcoin_database_impl_query_batch_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/query/batch/ecdsa.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/batch/prevalid.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/batch/schnorr.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/batch/silent.ipp

include_bitcoin_database_impl_query_consensusdir = \
    ${includedir}/bitcoin/database/impl/query/consensus

include_bitcoin_database_impl_query_consensus_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_block.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_chain_state.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_forks.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_populate.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_prevouts.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_states.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_strong.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_transaction.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/consensus/consensus_work.ipp

include_bitcoin_database_impl_query_navigatedir = \
    ${includedir}/bitcoin/database/impl/query/navigate

include_bitcoin_database_impl_query_navigate_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/query/navigate/navigate_arraymap.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/navigate/navigate_forward.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/navigate/navigate_hashmap.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/navigate/navigate_natural.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/navigate/navigate_reverse.ipp

include_bitcoin_database_impl_query_rig_pooldir = \
    ${includedir}/bitcoin/database/impl/query/rig_pool

include_bitcoin_database_impl_query_rig_pool_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/query/rig_pool/rig_pool_reader.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/rig_pool/rig_pool_writer.ipp

include_bitcoin_database_impl_query_tx_pooldir = \
    ${includedir}/bitcoin/database/impl/query/tx_pool

include_bitcoin_database_impl_query_tx_pool_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_compact.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_confirmable.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_coverage.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_estimate.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_index.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_reader.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_suffice.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_template.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/query/tx_pool/tx_pool_writer.ipp

include_bitcoin_database_impl_storedir = \
    ${includedir}/bitcoin/database/impl/store

include_bitcoin_database_impl_store_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/store/store.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_backup.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_close.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_compact.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_create.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_dump.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_events.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_open.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_open_load.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_reconfigure.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_reload.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_report.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_restore.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_snapshot.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_tables.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_trim.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/store/store_unload_close.ipp

include_bitcoin_database_impl_unspentdir = \
    ${includedir}/bitcoin/database/impl/unspent

include_bitcoin_database_impl_unspent_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/impl/unspent/unspent_counter.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/unspent/unspent_matcher.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/unspent/unspent_muhash.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/unspent/unspent_reader.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/unspent/unspent_scanner.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/unspent/unspent_serial.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/unspent/unspent_spans.ipp \
    ${srcdir}/../../include/bitcoin/database/impl/unspent/unspent_writer.ipp

include_bitcoin_database_locksdir = \
    ${includedir}/bitcoin/database/locks

include_bitcoin_database_locks_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/locks/file_lock.hpp \
    ${srcdir}/../../include/bitcoin/database/locks/flush_lock.hpp \
    ${srcdir}/../../include/bitcoin/database/locks/interprocess_lock.hpp \
    ${srcdir}/../../include/bitcoin/database/locks/locks.hpp

include_bitcoin_database_memorydir = \
    ${includedir}/bitcoin/database/memory

include_bitcoin_database_memory_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/memory/accessor.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/finalizer.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/memory.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/mman.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/mmap.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/mmaps.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/mstage.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/reader.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/release.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/settings.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/streamers.hpp \
    ${srcdir}/../../include/bitcoin/database/memory/utilities.hpp

include_bitcoin_database_memory_interfacesdir = \
    ${includedir}/bitcoin/database/memory/interfaces

include_bitcoin_database_memory_interfaces_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/memory/interfaces/storage.hpp

include_bitcoin_database_primitivesdir = \
    ${includedir}/bitcoin/database/primitives

include_bitcoin_database_primitives_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/primitives/arrayhead.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/arraymap.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/arraymaps.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/body.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/column.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/hashhead.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/hashmap.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/hashmaps.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/headmap.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/headmaps.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/iterator.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/keys.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/linkage.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/nohead.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/nomap.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/nomaps.hpp \
    ${srcdir}/../../include/bitcoin/database/primitives/primitives.hpp

include_bitcoin_database_querydir = \
    ${includedir}/bitcoin/database/query

include_bitcoin_database_query_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/query/rig_pool.hpp \
    ${srcdir}/../../include/bitcoin/database/query/tx_pool.hpp

include_bitcoin_database_tablesdir = \
    ${includedir}/bitcoin/database/tables

include_bitcoin_database_tables_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/tables/context.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/envelope.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/event.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/names.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/schema.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/table.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/tables.hpp

include_bitcoin_database_tables_archivesdir = \
    ${includedir}/bitcoin/database/tables/archives

include_bitcoin_database_tables_archives_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/tables/archives/header.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/archives/input.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/archives/ins.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/archives/output.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/archives/outs.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/archives/transaction.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/archives/txs.hpp

include_bitcoin_database_tables_cachesdir = \
    ${includedir}/bitcoin/database/tables/caches

include_bitcoin_database_tables_caches_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/tables/caches/ecdsa.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/caches/envelope.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/caches/pool.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/caches/prevalid.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/caches/prevout.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/caches/rig.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/caches/schnorr.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/caches/silent.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/caches/spends.hpp

include_bitcoin_database_tables_indexesdir = \
    ${includedir}/bitcoin/database/tables/indexes

include_bitcoin_database_tables_indexes_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/tables/indexes/duplicate.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/indexes/height.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/indexes/scan.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/indexes/state.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/indexes/strong.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/indexes/wtxid.hpp

include_bitcoin_database_tables_optionalsdir = \
    ${includedir}/bitcoin/database/tables/optionals

include_bitcoin_database_tables_optionals_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/tables/optionals/address.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/optionals/filter_bk.hpp \
    ${srcdir}/../../include/bitcoin/database/tables/optionals/filter_tx.hpp

include_bitcoin_database_typesdir = \
    ${includedir}/bitcoin/database/types

include_bitcoin_database_types_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/types/association.hpp \
    ${srcdir}/../../include/bitcoin/database/types/associations.hpp \
    ${srcdir}/../../include/bitcoin/database/types/block_amounts.hpp \
    ${srcdir}/../../include/bitcoin/database/types/block_state.hpp \
    ${srcdir}/../../include/bitcoin/database/types/constants.hpp \
    ${srcdir}/../../include/bitcoin/database/types/difference_set.hpp \
    ${srcdir}/../../include/bitcoin/database/types/fee_rate.hpp \
    ${srcdir}/../../include/bitcoin/database/types/header_state.hpp \
    ${srcdir}/../../include/bitcoin/database/types/history.hpp \
    ${srcdir}/../../include/bitcoin/database/types/multisig_view.hpp \
    ${srcdir}/../../include/bitcoin/database/types/point_set.hpp \
    ${srcdir}/../../include/bitcoin/database/types/pooled_block.hpp \
    ${srcdir}/../../include/bitcoin/database/types/pooled_tx.hpp \
    ${srcdir}/../../include/bitcoin/database/types/position.hpp \
    ${srcdir}/../../include/bitcoin/database/types/span.hpp \
    ${srcdir}/../../include/bitcoin/database/types/touch.hpp \
    ${srcdir}/../../include/bitcoin/database/types/type.hpp \
    ${srcdir}/../../include/bitcoin/database/types/types.hpp \
    ${srcdir}/../../include/bitcoin/database/types/unspent_coin.hpp \
    ${srcdir}/../../include/bitcoin/database/types/unspent_output.hpp \
    ${srcdir}/../../include/bitcoin/database/types/unspent_totals.hpp \
    ${srcdir}/../../include/bitcoin/database/types/wire.hpp

include_bitcoin_database_unspentdir = \
    ${includedir}/bitcoin/database/unspent

include_bitcoin_database_unspent_HEADERS = \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent.hpp \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent_counter.hpp \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent_matcher.hpp \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent_muhash.hpp \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent_reader.hpp \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent_scanner.hpp \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent_serial.hpp \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent_spans.hpp \
    ${srcdir}/../../include/bitcoin/database/unspent/unspent_writer.hpp

# Tests.
#==============================================================================
# Target test 'test/libbitcoin-database-test'
#------------------------------------------------------------------------------
if WITH_TESTS

check_PROGRAMS = test/libbitcoin-database-test

test_libbitcoin_database_test_CPPFLAGS = \
    ${src_libbitcoin_database_la_CPPFLAGS}

test_libbitcoin_database_test_LDFLAGS = \
    ${mingw_program_LDFLAGS} \
    ${src_libbitcoin_database_la_LDFLAGS}

test_libbitcoin_database_test_LDADD = \
    ${src_libbitcoin_database_la_LIBS} \
    ${src_libbitcoin_database_la_LIBADD}

test_libbitcoin_database_test_SOURCES = \
    ${srcdir}/../../test/error.cpp \
    ${srcdir}/../../test/main.cpp \
    ${srcdir}/../../test/settings.cpp \
    ${srcdir}/../../test/test.cpp \
    ${srcdir}/../../test/file/rotator.cpp \
    ${srcdir}/../../test/file/utilities.cpp \
    ${srcdir}/../../test/locks/file_lock.cpp \
    ${srcdir}/../../test/locks/flush_lock.cpp \
    ${srcdir}/../../test/locks/interprocess_lock.cpp \
    ${srcdir}/../../test/memory/accessor.cpp \
    ${srcdir}/../../test/memory/mmap.cpp \
    ${srcdir}/../../test/memory/release.cpp \
    ${srcdir}/../../test/memory/utilities.cpp \
    ${srcdir}/../../test/mocks/blocks.cpp \
    ${srcdir}/../../test/mocks/pooling.cpp \
    ${srcdir}/../../test/primitives/arrayhead.cpp \
    ${srcdir}/../../test/primitives/arraymap.cpp \
    ${srcdir}/../../test/primitives/body.cpp \
    ${srcdir}/../../test/primitives/hashhead.cpp \
    ${srcdir}/../../test/primitives/hashmap.cpp \
    ${srcdir}/../../test/primitives/hashmaps.cpp \
    ${srcdir}/../../test/primitives/headmap.cpp \
    ${srcdir}/../../test/primitives/headmaps.cpp \
    ${srcdir}/../../test/primitives/iterator.cpp \
    ${srcdir}/../../test/primitives/keys.cpp \
    ${srcdir}/../../test/primitives/linkage.cpp \
    ${srcdir}/../../test/primitives/nohead.cpp \
    ${srcdir}/../../test/primitives/nomap.cpp \
    ${srcdir}/../../test/query/amounts.cpp \
    ${srcdir}/../../test/query/confirmed.cpp \
    ${srcdir}/../../test/query/envelope_state.cpp \
    ${srcdir}/../../test/query/extent.cpp \
    ${srcdir}/../../test/query/fee_rate.cpp \
    ${srcdir}/../../test/query/filters.cpp \
    ${srcdir}/../../test/query/height.cpp \
    ${srcdir}/../../test/query/initialize.cpp \
    ${srcdir}/../../test/query/locator.cpp \
    ${srcdir}/../../test/query/merkle.cpp \
    ${srcdir}/../../test/query/properties_block.cpp \
    ${srcdir}/../../test/query/properties_tx.cpp \
    ${srcdir}/../../test/query/sequences.cpp \
    ${srcdir}/../../test/query/sizes.cpp \
    ${srcdir}/../../test/query/unspent.cpp \
    ${srcdir}/../../test/query/address/address_balance.cpp \
    ${srcdir}/../../test/query/address/address_history.cpp \
    ${srcdir}/../../test/query/address/address_outpoints.cpp \
    ${srcdir}/../../test/query/address/address_unspent.cpp \
    ${srcdir}/../../test/query/archive/chain_reader.cpp \
    ${srcdir}/../../test/query/archive/chain_writer.cpp \
    ${srcdir}/../../test/query/archive/wire_reader.cpp \
    ${srcdir}/../../test/query/archive/wire_writer.cpp \
    ${srcdir}/../../test/query/batch/ecdsa.cpp \
    ${srcdir}/../../test/query/batch/prevalid.cpp \
    ${srcdir}/../../test/query/batch/schnorr.cpp \
    ${srcdir}/../../test/query/batch/silent.cpp \
    ${srcdir}/../../test/query/consensus/consensus_block.cpp \
    ${srcdir}/../../test/query/consensus/consensus_chain_state.cpp \
    ${srcdir}/../../test/query/consensus/consensus_compact.cpp \
    ${srcdir}/../../test/query/consensus/consensus_forks.cpp \
    ${srcdir}/../../test/query/consensus/consensus_populate.cpp \
    ${srcdir}/../../test/query/consensus/consensus_prevouts.cpp \
    ${srcdir}/../../test/query/consensus/consensus_states.cpp \
    ${srcdir}/../../test/query/consensus/consensus_strong.cpp \
    ${srcdir}/../../test/query/consensus/consensus_transaction.cpp \
    ${srcdir}/../../test/query/consensus/consensus_work.cpp \
    ${srcdir}/../../test/query/navigate/navigate_arraymap.cpp \
    ${srcdir}/../../test/query/navigate/navigate_forward.cpp \
    ${srcdir}/../../test/query/navigate/navigate_hashmap.cpp \
    ${srcdir}/../../test/query/navigate/navigate_natural.cpp \
    ${srcdir}/../../test/query/navigate/navigate_reverse.cpp \
    ${srcdir}/../../test/query/rig_pool/rig_pool.cpp \
    ${srcdir}/../../test/query/tx_pool/tx_pool_confirmable.cpp \
    ${srcdir}/../../test/query/tx_pool/tx_pool_coverage.cpp \
    ${srcdir}/../../test/query/tx_pool/tx_pool_estimate.cpp \
    ${srcdir}/../../test/query/tx_pool/tx_pool_index.cpp \
    ${srcdir}/../../test/query/tx_pool/tx_pool_reader.cpp \
    ${srcdir}/../../test/query/tx_pool/tx_pool_suffice.cpp \
    ${srcdir}/../../test/query/tx_pool/tx_pool_template.cpp \
    ${srcdir}/../../test/query/tx_pool/tx_pool_writer.cpp \
    ${srcdir}/../../test/store/store.cpp \
    ${srcdir}/../../test/store/store_backup.cpp \
    ${srcdir}/../../test/store/store_close.cpp \
    ${srcdir}/../../test/store/store_create.cpp \
    ${srcdir}/../../test/store/store_dump.cpp \
    ${srcdir}/../../test/store/store_events.cpp \
    ${srcdir}/../../test/store/store_open.cpp \
    ${srcdir}/../../test/store/store_open_load.cpp \
    ${srcdir}/../../test/store/store_reconfigure.cpp \
    ${srcdir}/../../test/store/store_reload.cpp \
    ${srcdir}/../../test/store/store_report.cpp \
    ${srcdir}/../../test/store/store_restore.cpp \
    ${srcdir}/../../test/store/store_snapshot.cpp \
    ${srcdir}/../../test/store/store_tables.cpp \
    ${srcdir}/../../test/store/store_trim.cpp \
    ${srcdir}/../../test/store/store_unload_close.cpp \
    ${srcdir}/../../test/tables/envelope.cpp \
    ${srcdir}/../../test/tables/archives/header.cpp \
    ${srcdir}/../../test/tables/archives/input.cpp \
    ${srcdir}/../../test/tables/archives/ins.cpp \
    ${srcdir}/../../test/tables/archives/output.cpp \
    ${srcdir}/../../test/tables/archives/outs.cpp \
    ${srcdir}/../../test/tables/archives/transaction.cpp \
    ${srcdir}/../../test/tables/archives/txs.cpp \
    ${srcdir}/../../test/tables/caches/ecdsa.cpp \
    ${srcdir}/../../test/tables/caches/pool.cpp \
    ${srcdir}/../../test/tables/caches/prevalid.cpp \
    ${srcdir}/../../test/tables/caches/prevout.cpp \
    ${srcdir}/../../test/tables/caches/rig.cpp \
    ${srcdir}/../../test/tables/caches/schnorr.cpp \
    ${srcdir}/../../test/tables/caches/silent.cpp \
    ${srcdir}/../../test/tables/caches/spends.cpp \
    ${srcdir}/../../test/tables/indexes/duplicate.cpp \
    ${srcdir}/../../test/tables/indexes/height.cpp \
    ${srcdir}/../../test/tables/indexes/scan.cpp \
    ${srcdir}/../../test/tables/indexes/state.cpp \
    ${srcdir}/../../test/tables/indexes/strong.cpp \
    ${srcdir}/../../test/tables/indexes/wtxid.cpp \
    ${srcdir}/../../test/tables/optional/address.cpp \
    ${srcdir}/../../test/tables/optional/filter_bk.cpp \
    ${srcdir}/../../test/tables/optional/filter_tx.cpp \
    ${srcdir}/../../test/types/difference_set.cpp \
    ${srcdir}/../../test/types/history.cpp \
    ${srcdir}/../../test/types/span.cpp \
    ${srcdir}/../../test/types/unspent_output.cpp \
    ${srcdir}/../../test/unspent/unspent_commitment.cpp

TESTS = test_runner.sh

endif WITH_TESTS
