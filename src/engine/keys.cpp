#include "keys.h"

#include <algorithm>

namespace oxide
{
    Keys::Effect Keys::setMode (int function, int direction, bool memory)
    {
        direction_ = direction;
        const bool modeChanged = memory != memory_;
        memory_ = memory;
        if (function == function_ && ! modeChanged)
            return {};
        const bool wasHolding = holding();
        function_ = function;
        // HOLD let go: the keys no hand holds go
        if (wasHolding && ! holding() && ! pedal_)
            dropLetGo();
        if (count_ == 0 && ! remembering())
            return {};
        // NORM, DUO and ARP choose their keys each their own way
        Effect effect = choose (true);
        effect.took = false;
        return effect;
    }

    void Keys::space (bool down)
    {
        // pressed with no key down, it clears the arpeggiator's memory; held, it keeps the memory open
        if (down && ! spaceDown_ && downCount_ == 0 && remembering())
            rememberedCount_ = 0;
        spaceDown_ = down;
    }

    Keys::Effect Keys::press (int key)
    {
        if (key < 0 || key > 127)
            return {};
        Effect effect;
        effect.alone = downCount_ == 0;
        // the arpeggiator's memory: a key with no other key (nor SPACE) down starts a new set of notes
        if (remembering())
        {
            if (effect.alone && ! spaceDown_)
                rememberedCount_ = 0;
            removeFrom (remembered_, rememberedCount_, key);
            if (rememberedCount_ < key::kMaxHeld)
                remembered_[(size_t) rememberedCount_++] = key;
        }
        if (! down_[(size_t) key])
        {
            down_[(size_t) key] = true;
            ++downCount_;
        }
        // HOLD: a key played with none down starts anew
        if (holding() && effect.alone)
            count_ = 0;
        const bool others = count_ > 0;
        removeFrom (held_, count_, key);
        if (count_ < key::kMaxHeld)
            held_[(size_t) count_++] = key;
        const Effect chosen = choose (others);
        effect.moved = chosen.moved;
        effect.legato = chosen.legato;
        // a key played takes effect, but in DUO only when it is the lowest or the highest
        effect.took = kind() == kDuo ? chosen.moved : true;
        return effect;
    }

    Keys::Effect Keys::release (int key)
    {
        if (key < 0 || key > 127)
            return {};
        if (down_[(size_t) key])
        {
            down_[(size_t) key] = false;
            --downCount_;
        }
        if (holding() || pedal_)
            return {};
        removeFrom (held_, count_, key);
        // the arpeggiator from memory goes on as it was
        if (count_ == 0 || remembering())
            return {};
        // the key still held that sounds again takes effect
        Effect effect = choose (true);
        effect.took = effect.moved;
        return effect;
    }

    Keys::Effect Keys::pedal (bool down)
    {
        pedal_ = down;
        if (down || holding())
            return {};
        dropLetGo();
        if (count_ == 0 || remembering())
            return {};
        Effect effect = choose (true);
        effect.took = effect.moved;
        return effect;
    }

    int Keys::remembered (std::array<int, key::kMaxHeld>& keys) const
    {
        std::copy (remembered_.begin(), remembered_.begin() + rememberedCount_, keys.begin());
        return rememberedCount_;
    }

    void Keys::setRemembered (const int* keys, int count)
    {
        rememberedCount_ = 0;
        for (int i = 0; i < count && rememberedCount_ < key::kMaxHeld; ++i)
            if (keys[i] >= 0 && keys[i] <= 127)
                remembered_[(size_t) rememberedCount_++] = keys[i];
    }

    int Keys::arpKeys (std::array<int, key::kMaxHeld>& keys) const
    {
        const auto& list = remembering() ? remembered_ : held_;
        const int n = remembering() ? rememberedCount_ : count_;
        std::copy (list.begin(), list.begin() + n, keys.begin());
        std::sort (keys.begin(), keys.begin() + n);
        return n;
    }

    Keys::Effect Keys::step()
    {
        if (kind() != kArp)
            return {};
        std::array<int, key::kMaxHeld> keys {};
        const int n = arpKeys (keys);
        if (n == 0)
            return {};
        // where the arpeggio stands: its key, or (gone) its place
        int at = std::min (arpPlace_, n - 1);
        for (int i = 0; i < n; ++i)
            if (keys[(size_t) i] == key1_)
                at = i;
        if (n == 1)
            at = 0;
        else if (direction_ == kArpUp)
            at = (at + 1) % n;
        else if (direction_ == kArpDown)
            at = (at + n - 1) % n;
        else
        {
            if (arpWay_ > 0 && at + 1 >= n)
                arpWay_ = -1;
            else if (arpWay_ < 0 && at <= 0)
                arpWay_ = 1;
            at += arpWay_;
        }
        arpPlace_ = at;
        Effect effect;
        const int key = keys[(size_t) at];
        effect.moved = key != key1_ || key != key2_;
        effect.legato = true;
        key1_ = key2_ = key;
        return effect;
    }

    void Keys::clear()
    {
        count_ = downCount_ = 0;
        down_.fill (false);
        spaceDown_ = false;
    }

    void Keys::removeFrom (std::array<int, key::kMaxHeld>& list, int& count, int key)
    {
        int kept = 0;
        for (int i = 0; i < count; ++i)
            if (list[(size_t) i] != key)
                list[(size_t) kept++] = list[(size_t) i];
        count = kept;
    }

    void Keys::dropLetGo()
    {
        int kept = 0;
        for (int i = 0; i < count_; ++i)
            if (down_[(size_t) held_[(size_t) i]])
                held_[(size_t) kept++] = held_[(size_t) i];
        count_ = kept;
    }

    Keys::Effect Keys::choose (bool legato)
    {
        int first = key1_, second = key2_;
        switch (kind())
        {
            case kNorm:
                if (count_ == 0)
                    return {};
                first = second = held_[(size_t) count_ - 1];
                break;
            case kDuo:
                if (count_ == 0)
                    return {};
                first = 127;
                second = 0;
                for (int i = 0; i < count_; ++i)
                {
                    first = std::min (first, held_[(size_t) i]);
                    second = std::max (second, held_[(size_t) i]);
                }
                break;
            case kArp:
            default:
            {
                // the arpeggio goes on from its key while that is among its keys; else it starts at its first
                std::array<int, key::kMaxHeld> keys {};
                const int n = arpKeys (keys);
                if (n == 0)
                    return {};
                bool still = false;
                for (int i = 0; i < n; ++i)
                    if (keys[(size_t) i] == key1_)
                    {
                        still = true;
                        arpPlace_ = i;
                    }
                if (! still)
                {
                    arpPlace_ = direction_ == kArpDown ? n - 1 : 0;
                    arpWay_ = direction_ == kArpDown ? -1 : 1;
                }
                first = second = keys[(size_t) arpPlace_];
                break;
            }
        }
        Effect effect;
        effect.moved = first != key1_ || second != key2_;
        effect.legato = legato;
        key1_ = first;
        key2_ = second;
        return effect;
    }
}
