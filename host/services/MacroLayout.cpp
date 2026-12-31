#include "MacroLayout.h"

std::optional<MacroKey> MacroLayout::findKey(quint16 id) const
{
    for (const Page &page : pages) {
        for (const std::optional<MacroKey> &key : page) {
            if (key && key->id == id) return key;
        }
    }
    return std::nullopt;
}

bool MacroLayout::isEmpty() const
{
    for (const Page &page : pages) {
        for (const std::optional<MacroKey> &key : page) {
            if (key) return false;
        }
    }
    return true;
}

std::optional<int> MacroLayout::firstEmptySlot(int page) const
{
    for (int slot = 0; slot < SlotCount; ++slot) {
        if (!pages.at(page)[slot]) return slot;
    }
    return std::nullopt;
}
