#pragma once

#include <algorithm>
#include <cstdint>

namespace scope {

// Moves an index within a table, stopping at both ends.
template <typename Table>
int steppedIndex(int index, int steps, const Table &table)
{
    return int(std::clamp<std::int64_t>(std::int64_t(index) + steps, 0,
                                        std::int64_t(table.size()) - 1));
}

// Sets an index if it is new and inside the table. True if it changed.
template <typename Table>
bool assignIndex(int &current, int index, const Table &table)
{
    if (index == current || index < 0 || index >= int(table.size()))
        return false;
    current = index;
    return true;
}

} // namespace scope
