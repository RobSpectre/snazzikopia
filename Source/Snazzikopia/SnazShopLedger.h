#pragma once

// A permanent unlock is one bit. Slots are save IDs, independent of catalog order.
// Keep this small rule set standalone so it can be tested without Unreal.
struct FSnazShopLedger
{
    int Balance = 60;
    int Unlocks = 0;
    int Wardrobe = -1;
    int Garage = -1;

    static constexpr int Limit = 99999;
    static constexpr int Price(int Counter, int Item)
    {
        constexpr int Prices[3][3] = {{10, 15, 20}, {20, 25, 30}, {30, 45, 55}};
        return Counter >= 0 && Counter < 3 && Item >= 0 && Item < 3 ? Prices[Counter][Item] : 0;
    }

    bool Owns(int Counter, int Item) const
    {
        return Price(Counter, Item) && (Unlocks & (1 << (3 * Counter + Item))) != 0;
    }

    void Earn(int Amount)
    {
        if (Amount > 0) Balance += Amount > Limit - Balance ? Limit - Balance : Amount;
    }

    bool Choose(int Counter, int Item)
    {
        const int Cost = Price(Counter, Item);
        if (!Cost) return false;
        if (!Owns(Counter, Item))
        {
            if (Balance < Cost) return false;
            Balance -= Cost;
            Unlocks |= 1 << (3 * Counter + Item);
        }
        if (Counter == 1) Wardrobe = Item;
        if (Counter == 2) Garage = Item;
        return true;
    }

    // v1:balance:unlock bits:outfit+1:kart+1. Zero is the original outfit / no key.
    // Parse the entire record before replacing a live balance. Legacy journals are empty.
    template<class Char>
    bool Load(const Char* Data)
    {
        if (!Data || *Data++ != 'v' || *Data++ != '1') return false;
        int Fields[4] = {};
        for (int& Field : Fields)
        {
            if (*Data++ != ':' || *Data < '0' || *Data > '9') return false;
            while (*Data >= '0' && *Data <= '9')
            {
                Field = Field * 10 + (*Data++ - '0');
                if (Field > Limit) return false;
            }
        }
        if (*Data || Fields[1] > 511) return false;
        FSnazShopLedger Candidate{Fields[0], Fields[1], Fields[2]-1, Fields[3]-1};
        if (Candidate.Wardrobe >= 0 && !Candidate.Owns(1, Candidate.Wardrobe)) return false;
        if (Candidate.Garage >= 0 && !Candidate.Owns(2, Candidate.Garage)) return false;
        *this = Candidate;
        return true;
    }
};
