#include "ClimateObservation.h"
#include "ClimateFile.h"
#include "Containers/Array.h"
#include "Containers/StringConv.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Templates/SharedPointer.h"
#include <string>

namespace Farm::Climate
{
void Observe(FJsonObject& State, std::string_view PlaceId)
{
    const Catalog& Loaded = PackagedCatalog();
    const std::string PlaceText(PlaceId);
    auto Record = MakeShared<FJsonObject>();
    State.SetObjectField(TEXT("climate"), Record);
    Record->SetStringField(TEXT("revision"), UTF8_TO_TCHAR(Loaded.Revision.c_str()));
    Record->SetStringField(TEXT("file_sha1"), PackagedClimateHash());
    Record->SetStringField(TEXT("place"), UTF8_TO_TCHAR(PlaceText.c_str()));

    const Region* Area = Loaded.ForPlace(PlaceId);
    if (!Area)
    {
        Record->SetStringField(TEXT("error"), TEXT("Unknown climate place"));
        return;
    }
    Record->SetStringField(TEXT("region"), UTF8_TO_TCHAR(Area->Id.c_str()));
    const Profile* Settings = Loaded.ForRegion(Area->Id);
    if (!Settings)
    {
        Record->SetStringField(TEXT("error"), TEXT("Unknown climate profile"));
        return;
    }
    Record->SetStringField(TEXT("profile"), UTF8_TO_TCHAR(Settings->Id.c_str()));
    Record->SetNumberField(TEXT("period_seconds"), Settings->PeriodSeconds);
    Record->SetNumberField(TEXT("transition_seconds"), Settings->TransitionSeconds);

    TArray<TSharedPtr<FJsonValue>> Bins, Conditions;
    for (const auto Width : Settings->Bins)
        Bins.Add(MakeShared<FJsonValueNumber>(Width));
    for (const auto& EventSettings : Settings->Conditions)
    {
        TArray<TSharedPtr<FJsonValue>> Values;
        for (double Value : {EventSettings.Cloud, EventSettings.Precipitation, EventSettings.Mist, EventSettings.Wind})
            Values.Add(MakeShared<FJsonValueNumber>(Value));
        Conditions.Add(MakeShared<FJsonValueArray>(MoveTemp(Values)));
    }
    Record->SetArrayField(TEXT("bins"), MoveTemp(Bins));
    Record->SetArrayField(TEXT("conditions"), MoveTemp(Conditions));
}
}
