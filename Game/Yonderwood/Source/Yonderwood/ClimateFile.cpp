#include "ClimateFile.h"

#include "ClimateImport.h"
#include "Containers/Array.h"
#include "Containers/StringConv.h"
#include "CoreGlobals.h"
#include "HAL/FileManager.h"
#include "Logging/LogMacros.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include <string>
#include <string_view>

namespace Farm::Climate
{
namespace
{
struct LoadedClimate
{
    Catalog Data;
    FString Hash;
};

LoadedClimate LoadClimate()
{
    const FString Path = FPaths::ProjectContentDir() / TEXT("Tuning/climates.json");
    const int64 Size = IFileManager::Get().FileSize(*Path);
    if (Size < 0)
        UE_LOG(LogTemp, Fatal, TEXT("Missing climate catalog at %s"), *Path);
    if (Size == 0 || Size > 1024 * 1024)
        UE_LOG(LogTemp, Fatal, TEXT("%s: expected 1 to 1048576 bytes"), *Path);

    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.Num() != Size)
        UE_LOG(LogTemp, Fatal, TEXT("Unable to read complete climate catalog at %s"), *Path);

    LoadedClimate Loaded;
    std::string Error;
    const std::string_view Json(reinterpret_cast<const char*>(Bytes.GetData()), Bytes.Num());
    if (!Import(Json, Loaded.Data, Error))
        UE_LOG(LogTemp, Fatal, TEXT("%s: %s"), *Path, UTF8_TO_TCHAR(Error.c_str()));

    Loaded.Hash = FSHA1::HashBuffer(Bytes.GetData(), Bytes.Num()).ToString().ToLower();
    return Loaded;
}

const LoadedClimate& ClimateFile()
{
    static const LoadedClimate Loaded = LoadClimate();
    return Loaded;
}
}

const Catalog& PackagedCatalog()
{
    return ClimateFile().Data;
}

const FString& PackagedClimateHash()
{
    return ClimateFile().Hash;
}
}
