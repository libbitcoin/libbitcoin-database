/**
 * Copyright (c) 2011-2026 libbitcoin developers
 *
 * This file is part of libbitcoin.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef LIBBITCOIN_DATABASE_TYPES_WIRE_HPP
#define LIBBITCOIN_DATABASE_TYPES_WIRE_HPP

#include <bitcoin/database/define.hpp>
#include <bitcoin/database/memory/memory.hpp>
#include <bitcoin/database/types/type.hpp>

namespace libbitcoin {
namespace database {

/// Table accessors held across block write.
struct accessors
{
    memory input;
    memory output;
    memory ins;
    memory outs;
    memory tx;
};

/// Table links allocated to tx of block write.
struct allocation
{
    tx_link tx_fk;
    input_link in_fk;
    output_link out_fk;
    ins_link ins_fk;
    outs_link outs_fk;
};

/// Table accessors held across wire read.
struct wire_accessors
{
    memory tx;
    memory ins;
    memory puts;
    memory input;
    memory output;
};

} // namespace database
} // namespace libbitcoin

#endif
