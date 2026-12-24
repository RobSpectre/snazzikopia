#include "SnazHUD.h"

#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TextureResource.h"

namespace SnazArtwork
{
    // Runtime PNG import creates just one mip. Make the smaller levels once so
    // fine poster details remain stable as the ticket animates or scales down.
    static void MakeMips(FTexturePlatformData& Data)
    {
        if (Data.PixelFormat != PF_B8G8R8A8 || Data.Mips.Num() != 1) return;
        while (Data.Mips.Last().SizeX > 1 || Data.Mips.Last().SizeY > 1)
        {
            FTexture2DMipMap& Source = Data.Mips.Last();
            const int32 W = Source.SizeX, H = Source.SizeY;
            if (!Source.BulkData.IsBulkDataLoaded() ||
                Source.BulkData.GetBulkDataSize() != int64(W) * H * int64(sizeof(FColor))) break;
            const int32 HalfW = FMath::Max(1, W/2), HalfH = FMath::Max(1, H/2);
            const auto* Pixels = static_cast<const FColor*>(Source.BulkData.LockReadOnly());
            auto* Next = new FTexture2DMipMap(HalfW, HalfH, 1);
            Next->BulkData.Lock(LOCK_READ_WRITE);
            auto* Result = reinterpret_cast<FColor*>(Next->BulkData.Realloc(int64(HalfW) * HalfH * sizeof(FColor)));
            for (int32 Y=0; Y<HalfH; ++Y)
            {
                const int32 Top = Y*H/HalfH, Bottom = (Y+1)*H/HalfH;
                for (int32 X=0; X<HalfW; ++X)
                {
                    const int32 Left = X*W/HalfW, Right = (X+1)*W/HalfW;
                    // Average in linear light with alpha as the weight, then
                    // return to straight alpha for Canvas' translucent blend.
                    FLinearColor Sum(0,0,0,0);
                    for (int32 J=Top; J<Bottom; ++J)
                    for (int32 I=Left; I<Right; ++I)
                    {
                        const FLinearColor C = FLinearColor::FromSRGBColor(Pixels[J*W+I]);
                        Sum.R += C.R*C.A;
                        Sum.G += C.G*C.A;
                        Sum.B += C.B*C.A;
                        Sum.A += C.A;
                    }
                    const float Inv = Sum.A > 0.f ? 1.f/Sum.A : 0.f;
                    Result[Y*HalfW+X] = FLinearColor(Sum.R*Inv, Sum.G*Inv, Sum.B*Inv,
                        Sum.A/((Right-Left)*(Bottom-Top))).ToFColorSRGB();
                }
            }
            Next->BulkData.Unlock();
            Source.BulkData.Unlock();
            Data.Mips.Add(Next);
        }
    }
}

UTexture2D* ASnazHUD::Artwork(const FString& Leaf)
{
    if (const auto* Cached = ArtworkCache.Find(Leaf)) return Cached->Get();
    if (!Leaf.EndsWith(TEXT(".png")) || Leaf.Contains(TEXT("/")) || Leaf.Contains(TEXT("\\")))
        return nullptr;

    const FString Path = FPaths::ProjectContentDir() / TEXT("Data/Art") / Leaf;
    TArray<uint8> Bytes;
    UTexture2D* Image = FFileHelper::LoadFileToArray(Bytes, *Path) && !Bytes.IsEmpty()
        ? FImageUtils::ImportBufferAsTexture2D(Bytes) : nullptr;
    // Remember a failed lookup too. The fallback HUD must not read disk on
    // every frame if an optional image was omitted from a package.
    ArtworkCache.Add(Leaf, Image);
    if (!Image)
    {
        UE_LOG(LogTemp, Warning, TEXT("Could not load Snazzikopia artwork %s"), *Leaf);
        return nullptr;
    }

    // The importer starts an upload immediately. Let it finish before
    // changing platform data shared with the render thread.
    Image->ReleaseResource();
    Image->NeverStream = true;
    Image->SRGB = true;
    Image->LODGroup = TEXTUREGROUP_UI;
    Image->CompressionSettings = TC_EditorIcon;
    Image->AddressX = TA_Clamp;
    Image->AddressY = TA_Clamp;
    Image->Filter = TF_Trilinear;
    if (FTexturePlatformData* Data = Image->GetPlatformData()) SnazArtwork::MakeMips(*Data);
    Image->UpdateResource();
    return Image;
}
