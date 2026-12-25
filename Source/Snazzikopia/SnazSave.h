#pragma once

#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"

namespace SnazSave
{
    // Put a save the game cannot read out of harm's way before a new one is
    // written over it. The copy sits beside it as NAME_Unread1, 2 and so on.
    inline void Keep(const FString& Slot)
    {
        TArray<uint8> Bytes, Held;
        if (!UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0) || Bytes.IsEmpty()) return;
        for (int32 I = 1; I <= 9; ++I)
        {
            const FString Copy = FString::Printf(TEXT("%s_Unread%d"), *Slot, I);
            if (!UGameplayStatics::DoesSaveGameExist(Copy, 0))
            {
                const bool bKept = UGameplayStatics::SaveDataToSlot(Bytes, Copy, 0);
                UE_LOG(LogTemp, Warning, TEXT("Snazzikopia could not read %s. %s %s."), *Slot,
                    bKept ? TEXT("Kept a copy as") : TEXT("Failed to copy it to"), *Copy);
                return;
            }
            if (UGameplayStatics::LoadDataFromSlot(Held, Copy, 0) && Held == Bytes) return;
        }
    }
}
