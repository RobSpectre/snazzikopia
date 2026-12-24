#include "../Source/Snazzikopia/SnazShopLedger.h"
#include <cassert>
#include <climits>
#include <string>

int main()
{
    FSnazShopLedger Money;
    assert(Money.Choose(0,0) && Money.Choose(1,0) && Money.Choose(2,0));
    assert(Money.Balance == 0 && Money.Unlocks == 73);
    assert(!Money.Choose(2,1) && !Money.Choose(-1,2) && !Money.Choose(0,3));
    assert(Money.Choose(2,0) && Money.Balance == 0 && Money.Garage == 0);
    Money.Earn(-10);
    assert(Money.Balance == 0);
    Money.Earn(INT_MAX);
    assert(Money.Balance == Money.Limit);
    for (const char* Bad : {"", "v2:0:0:0:0", "v1:3::0:0", "v1:50:0:0", "v1:1:512:1:0",
                           "v1:2:0:0:3", "v1:0:0:1:0", "v1:-3:0:0:0", "v1:999999999999:0:0:0",
                           "v1:0:0:0:0x", "v1:0:511:4:0"})
        assert(!Money.Load(Bad) && Money.Balance == Money.Limit && Money.Unlocks == 73);
    assert(Money.Load(L"v1:0:73:1:1") && Money.Wardrobe == 0 && Money.Garage == 0);
    for (int Mask = 0; Mask < 512; ++Mask)
    {
        const auto Data = "v1:60:" + std::to_string(Mask) + ":0:0";
        assert(Money.Load(Data.c_str()));
        for (int I = 0; I < 9; ++I)
        {
            const int Shop = I / 3, Item = I % 3;
            auto Test = Money;
            assert(Test.Choose(Shop, Item) && Test.Choose(Shop, Item));
            assert(Test.Balance == 60 - ((Mask & (1 << I)) ? 0 : Test.Price(Shop, Item)));
            assert(Test.Owns(Shop, Item));
        }
    }
}
