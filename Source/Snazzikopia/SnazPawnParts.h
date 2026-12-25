#pragma once

// Sizes and small helpers shared by SnazPawn.cpp, SnazCamera.cpp and SnazBuild.cpp.
#include "SnazCity.h"
#include "SnazGrid.h"
#include "SnazPawn.h"

namespace SnazMotion
{
    inline constexpr float Radius = 29.f;
    inline constexpr float Height = 166.f;
    inline constexpr float Gravity = 2300.f;
    inline constexpr double StepHeight = 51.0;
    inline constexpr int32 HistoryLimit = 256;

    inline FVector Base(const FIntVector& Cell)
    {
        return FVector(Cell.X * SnazGrid::Width, Cell.Y * SnazGrid::Width, Cell.Z * SnazGrid::Rise);
    }

    inline int32 Levels(const FSnazBlock& Block)
    {
        return Block.Height <= SnazGrid::Rise + 0.01f ? 1 : 2;
    }

    inline bool Inside(const FIntVector& Cell, FIntPoint Min, FIntPoint Max)
    {
        return Cell.X >= Min.X && Cell.X <= Max.X && Cell.Y >= Min.Y && Cell.Y <= Max.Y;
    }

    inline FSnazPiece KitPart(const FSnazPiece& Kit, const FSnazKitMember& Member)
    {
        FIntVector Offset = Member.Offset;
        SnazGrid::RotateOffset(Offset.X, Offset.Y, Kit.Turn);
        FSnazPiece Part;
        Part.Id = Member.Id;
        Part.Cell = Kit.Cell + Offset;
        Part.Turn = (Member.Turn + Kit.Turn) % 4;
        return Part;
    }

    inline FString Slot(int64 Revision)
    {
        // Keep the previous complete snapshot until a newer save succeeds.
        return (Revision & 1) ? TEXT("Snazzikopia_Builds_A") : TEXT("Snazzikopia_Builds_B");
    }
}
