// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "CrosshairProfileSubsystem.h"

#include "JsonObjectConverter.h"
#include "SharedCrosshairLog.h"
#include "SharedCrosshairSettings.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/App.h"
#include "Misc/CoreMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#define LOCTEXT_NAMESPACE "CrosshairProfileSubsystem"

namespace
{
	static const FString FileVersionField = TEXT("FileVersion");
	static const FString SelectedProfileField = TEXT("SelectedProfile");
	static const FString ProfilesRootField = TEXT("Profiles");
	static const FString DefaultProfileFileName = TEXT("CrosshairProfiles.json");
	static constexpr int32 CurrentFileVersion = 1;

	FString NormalizeRelativeProfilePath(const FString& RelativePath)
	{
		return RelativePath.IsEmpty()
			? FString(TEXT("CrosshairProfiles.json"))
			: RelativePath;
	}
}

bool UCrosshairProfileSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	return Super::ShouldCreateSubsystem(Outer)
		&& !IsRunningDedicatedServer()
		&& (!Settings || Settings->bEnableProfileStorage);
}

void UCrosshairProfileSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	InitializeProfiles();
}

void UCrosshairProfileSubsystem::Deinitialize()
{
	if (bDirty)
	{
		FlushProfiles();
	}

	Super::Deinitialize();
}

bool UCrosshairProfileSubsystem::InitializeProfiles()
{
	if (!bLoaded && !LoadProfilesFromDisk())
	{
		return false;
	}

	if (!EnsureProfileExists())
	{
		return false;
	}

	return true;
}

bool UCrosshairProfileSubsystem::ReloadProfiles()
{
	if (!LoadProfilesFromDisk() || !EnsureProfileExists())
	{
		return false;
	}

	return true;
}

bool UCrosshairProfileSubsystem::FlushProfiles()
{
	if (!SaveProfilesToDisk())
	{
		UE_LOG(LogSharedCrosshair, Warning, TEXT("Failed to flush crosshair profiles to disk."));
		return false;
	}

	bDirty = false;
	return true;
}

FString UCrosshairProfileSubsystem::GetProfilesFilePath() const
{
	return GetConfiguredProfilesFilePath();
}

bool UCrosshairProfileSubsystem::SaveProfile(const FCrosshairProfile& Profile)
{
	FString ProfileName;
	if (!TryNormalizeProfileName(Profile.ProfileName.ToString(), ProfileName))
	{
		return false;
	}

	FCrosshairProfile SanitizedProfile = Profile;
	SanitizedProfile.ProfileName = FName(*ProfileName);
	SanitizedProfile.Sanitize();

	const bool bIsNewProfile = !Profiles.Contains(ProfileName);
	if (bIsNewProfile && Profiles.Num() >= GetMaxProfileCount())
	{
		return false;
	}

	Profiles.Add(ProfileName, SanitizedProfile);
	bLoaded = true;
	bDirty = true;

	OnProfileSaved.Broadcast(SanitizedProfile);

	return FlushProfilesIfImmediate();
}

bool UCrosshairProfileSubsystem::CreateProfile(const FString& ProfileName)
{
	FString NormalizedProfileName;
	if (!TryNormalizeProfileName(ProfileName, NormalizedProfileName))
	{
		return false;
	}

	// SaveProfile overwrites an existing profile; creating one must not.
	if (Profiles.Contains(NormalizedProfileName))
	{
		UE_LOG(LogSharedCrosshair, Warning, TEXT("Rejected new crosshair profile '%s' because a profile with that name already exists."), *NormalizedProfileName);
		return false;
	}

	FCrosshairProfile NewProfile = GetSelectedProfileOrDefault();
	NewProfile.ProfileName = FName(*NormalizedProfileName);

	return SaveProfile(NewProfile) && SetSelectedProfileName(NormalizedProfileName);
}

bool UCrosshairProfileSubsystem::LoadProfile(const FString& ProfileName, FCrosshairProfile& OutProfile) const
{
	FString NormalizedProfileName;
	if (!TryNormalizeProfileName(ProfileName, NormalizedProfileName))
	{
		return false;
	}

	if (const FCrosshairProfile* Profile = Profiles.Find(NormalizedProfileName))
	{
		OutProfile = *Profile;
		return true;
	}

	return false;
}

bool UCrosshairProfileSubsystem::HasProfile(const FString& ProfileName) const
{
	FString NormalizedProfileName;
	return TryNormalizeProfileName(ProfileName, NormalizedProfileName) && Profiles.Contains(NormalizedProfileName);
}

bool UCrosshairProfileSubsystem::DeleteProfile(const FString& ProfileName)
{
	FString NormalizedProfileName;
	if (!TryNormalizeProfileName(ProfileName, NormalizedProfileName) || !Profiles.Contains(NormalizedProfileName))
	{
		return false;
	}

	Profiles.Remove(NormalizedProfileName);

	if (SelectedProfileName == NormalizedProfileName)
	{
		SelectFallbackProfile();
	}

	bDirty = true;
	OnProfileDeleted.Broadcast(FName(*NormalizedProfileName));

	return FlushProfilesIfImmediate();
}

bool UCrosshairProfileSubsystem::RenameProfile(const FString& OldProfileName, const FString& NewProfileName)
{
	FString NormalizedOldProfileName;
	FString NormalizedNewProfileName;
	if (!TryNormalizeProfileName(OldProfileName, NormalizedOldProfileName) || !TryNormalizeProfileName(NewProfileName, NormalizedNewProfileName))
	{
		return false;
	}

	if (NormalizedOldProfileName == NormalizedNewProfileName)
	{
		return Profiles.Contains(NormalizedOldProfileName);
	}

	if (!Profiles.Contains(NormalizedOldProfileName) || Profiles.Contains(NormalizedNewProfileName))
	{
		return false;
	}

	FCrosshairProfile RenamedProfile = Profiles[NormalizedOldProfileName];
	RenamedProfile.ProfileName = FName(*NormalizedNewProfileName);
	RenamedProfile.Sanitize();

	Profiles.Remove(NormalizedOldProfileName);
	Profiles.Add(NormalizedNewProfileName, RenamedProfile);

	const bool bWasSelectedProfile = SelectedProfileName == NormalizedOldProfileName;
	if (bWasSelectedProfile)
	{
		SelectedProfileName = NormalizedNewProfileName;
	}

	bDirty = true;

	OnProfileDeleted.Broadcast(FName(*NormalizedOldProfileName));
	if (bWasSelectedProfile)
	{
		OnSelectedProfileChanged.Broadcast(RenamedProfile.ProfileName, RenamedProfile);
	}
	else
	{
		OnProfileSaved.Broadcast(RenamedProfile);
	}

	return FlushProfilesIfImmediate();
}

bool UCrosshairProfileSubsystem::ResetProfileToDefault(const FString& ProfileName)
{
	FString NormalizedProfileName;
	if (!TryNormalizeProfileName(ProfileName, NormalizedProfileName) || !Profiles.Contains(NormalizedProfileName))
	{
		return false;
	}

	const FCrosshairProfile DefaultProfile = MakeDefaultProfile(NormalizedProfileName);
	Profiles.Add(NormalizedProfileName, DefaultProfile);
	bDirty = true;

	OnProfileSaved.Broadcast(DefaultProfile);

	return FlushProfilesIfImmediate();
}

TArray<FString> UCrosshairProfileSubsystem::GetAllProfileNames() const
{
	TArray<FString> Result;
	Profiles.GenerateKeyArray(Result);
	Result.Sort();
	return Result;
}

bool UCrosshairProfileSubsystem::SetSelectedProfileName(const FString& ProfileName)
{
	FString NormalizedProfileName;
	if (!TryNormalizeProfileName(ProfileName, NormalizedProfileName) || !Profiles.Contains(NormalizedProfileName))
	{
		return false;
	}

	if (SelectedProfileName == NormalizedProfileName)
	{
		return true;
	}

	SelectedProfileName = NormalizedProfileName;
	bDirty = true;

	OnSelectedProfileChanged.Broadcast(FName(*SelectedProfileName), Profiles[SelectedProfileName]);

	return FlushProfilesIfImmediate();
}

bool UCrosshairProfileSubsystem::GetSelectedProfileName(FString& OutProfileName) const
{
	OutProfileName = SelectedProfileName;
	return !OutProfileName.IsEmpty();
}

bool UCrosshairProfileSubsystem::LoadSelectedProfile(FCrosshairProfile& OutProfile) const
{
	return LoadProfile(SelectedProfileName, OutProfile);
}

FCrosshairProfile UCrosshairProfileSubsystem::GetSelectedProfileOrDefault() const
{
	FCrosshairProfile Profile;
	if (LoadSelectedProfile(Profile))
	{
		Profile.Sanitize();
		return Profile;
	}

	return MakeDefaultProfile(GetDefaultProfileName());
}

bool UCrosshairProfileSubsystem::ResetSelectedProfileToDefault()
{
	return ResetProfileToDefault(SelectedProfileName);
}

bool UCrosshairProfileSubsystem::LoadProfilesFromDisk()
{
	Profiles.Reset();
	SelectedProfileName.Reset();

	const FString FilePath = GetConfiguredProfilesFilePath();

	if (!FPaths::FileExists(FilePath))
	{
		bLoaded = true;
		bDirty = false;
		return true;
	}

	FString JsonString;
	if (!FFileHelper::LoadFileToString(JsonString, *FilePath))
	{
		return ResetProfilesToDefaultAndFlush(TEXT("the file could not be read"));
	}

	TSharedPtr<FJsonObject> RootObject;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
	if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
	{
		return ResetProfilesToDefaultAndFlush(TEXT("the JSON is invalid"));
	}

	int32 FileVersion = CurrentFileVersion;
	RootObject->TryGetNumberField(FileVersionField, FileVersion);
	if (FileVersion > CurrentFileVersion)
	{
		return ResetProfilesToDefaultAndFlush(TEXT("the file version is newer than this plugin version"));
	}

	RootObject->TryGetStringField(SelectedProfileField, SelectedProfileName);
	if (!SelectedProfileName.IsEmpty())
	{
		FString NormalizedSelectedProfileName;
		if (TryNormalizeProfileName(SelectedProfileName, NormalizedSelectedProfileName))
		{
			SelectedProfileName = NormalizedSelectedProfileName;
		}
		else
		{
			UE_LOG(LogSharedCrosshair, Warning, TEXT("Selected crosshair profile '%s' has an invalid name. Another profile will be selected."), *SelectedProfileName);
			SelectedProfileName.Reset();
		}
	}

	bool bSkippedProfiles = false;
	const TSharedPtr<FJsonObject>* ProfilesObjectPtr = nullptr;
	if (RootObject->TryGetObjectField(ProfilesRootField, ProfilesObjectPtr) && ProfilesObjectPtr && ProfilesObjectPtr->IsValid())
	{
		auto TryLoadProfile = [this, ProfilesObjectPtr](const FString& ProfileName)
		{
			FString NormalizedProfileName;
			if (!TryNormalizeProfileName(ProfileName, NormalizedProfileName))
			{
				UE_LOG(LogSharedCrosshair, Warning, TEXT("Skipped crosshair profile '%s' because its name is invalid."), *ProfileName);
				return false;
			}

			const TSharedPtr<FJsonObject>* ProfileObjectPtr = nullptr;
			if (!(*ProfilesObjectPtr)->TryGetObjectField(ProfileName, ProfileObjectPtr) || !ProfileObjectPtr || !ProfileObjectPtr->IsValid())
			{
				UE_LOG(LogSharedCrosshair, Warning, TEXT("Skipped crosshair profile '%s' because it is not a valid JSON object."), *ProfileName);
				return false;
			}

			FCrosshairProfile Profile;
			if (FJsonObjectConverter::JsonObjectToUStruct(ProfileObjectPtr->ToSharedRef(), FCrosshairProfile::StaticStruct(), &Profile, 0, 0))
			{
				Profile.ProfileName = FName(*NormalizedProfileName);

				Profile.Sanitize();
				Profiles.Add(NormalizedProfileName, Profile);
				return true;
			}

			UE_LOG(LogSharedCrosshair, Warning, TEXT("Skipped crosshair profile '%s' because it could not be deserialized."), *ProfileName);
			return false;
		};

		if (!SelectedProfileName.IsEmpty())
		{
			bSkippedProfiles |= !TryLoadProfile(SelectedProfileName);
		}

		TArray<FString> ProfileNames;
		for (const auto& Pair : (*ProfilesObjectPtr)->Values)
		{
			ProfileNames.Add(FString(Pair.Key));
		}
		ProfileNames.Sort();

		const int32 MaxProfileCount = GetMaxProfileCount();
		for (const FString& ProfileName : ProfileNames)
		{
			if (ProfileName == SelectedProfileName || Profiles.Contains(ProfileName))
			{
				continue;
			}

			if (Profiles.Num() >= MaxProfileCount)
			{
				UE_LOG(LogSharedCrosshair, Warning, TEXT("Skipped crosshair profile '%s' because MaxProfileCount (%d) was reached."), *ProfileName, MaxProfileCount);
				bSkippedProfiles = true;
				continue;
			}

			if (!TryLoadProfile(ProfileName))
			{
				bSkippedProfiles = true;
			}
		}
	}
	else
	{
		UE_LOG(LogSharedCrosshair, Warning, TEXT("Crosshair profile file does not contain a valid '%s' object. A profile will be created from DefaultProfile."), *ProfilesRootField);
	}

	if (SelectedProfileName.IsEmpty() || !Profiles.Contains(SelectedProfileName))
	{
		const FString InvalidSelectedProfileName = SelectedProfileName;
		if (!InvalidSelectedProfileName.IsEmpty())
		{
			UE_LOG(LogSharedCrosshair, Warning, TEXT("Selected crosshair profile '%s' was not loaded. Another profile will be selected."), *InvalidSelectedProfileName);
		}
		else
		{
			UE_LOG(LogSharedCrosshair, Warning, TEXT("Crosshair profile file has no selected profile. Another profile will be selected."));
		}

		if (!SelectFallbackProfile())
		{
			return false;
		}
	}
	else
	{
		bDirty = bSkippedProfiles;
	}

	bLoaded = true;
	return true;
}

bool UCrosshairProfileSubsystem::SaveProfilesToDisk() const
{
	TSharedPtr<FJsonObject> RootObject = MakeShared<FJsonObject>();
	TSharedPtr<FJsonObject> ProfilesObject = MakeShared<FJsonObject>();

	RootObject->SetNumberField(FileVersionField, CurrentFileVersion);

	for (const TPair<FString, FCrosshairProfile>& Pair : Profiles)
	{
		TSharedPtr<FJsonObject> ProfileObject = MakeShared<FJsonObject>();
		if (!FJsonObjectConverter::UStructToJsonObject(FCrosshairProfile::StaticStruct(), &Pair.Value, ProfileObject.ToSharedRef(), 0, 0))
		{
			UE_LOG(LogSharedCrosshair, Warning, TEXT("Failed to serialize crosshair profile '%s' to JSON."), *Pair.Key);
			return false;
		}

		ProfilesObject->SetObjectField(Pair.Key, ProfileObject);
	}

	RootObject->SetObjectField(ProfilesRootField, ProfilesObject);
	if (!SelectedProfileName.IsEmpty())
	{
		RootObject->SetStringField(SelectedProfileField, SelectedProfileName);
	}

	FString OutputString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
	if (!FJsonSerializer::Serialize(RootObject.ToSharedRef(), Writer))
	{
		UE_LOG(LogSharedCrosshair, Warning, TEXT("Failed to serialize the crosshair profile store to JSON text."));
		return false;
	}

	const FString FilePath = GetConfiguredProfilesFilePath();
	const FString FileDirectory = FPaths::GetPath(FilePath);
	if (!IFileManager::Get().MakeDirectory(*FileDirectory, true))
	{
		UE_LOG(LogSharedCrosshair, Warning, TEXT("Failed to create crosshair profile directory '%s'."), *FileDirectory);
		return false;
	}

	const FString TempFilePath = FilePath + TEXT(".tmp");
	if (!FFileHelper::SaveStringToFile(OutputString, *TempFilePath))
	{
		UE_LOG(LogSharedCrosshair, Warning, TEXT("Failed to write temporary crosshair profile file '%s'."), *TempFilePath);
		return false;
	}

	if (!IFileManager::Get().Move(*FilePath, *TempFilePath, true, true))
	{
		UE_LOG(LogSharedCrosshair, Warning, TEXT("Failed to replace crosshair profile file '%s' with temporary file '%s'."), *FilePath, *TempFilePath);
		IFileManager::Get().Delete(*TempFilePath, false, true);
		return false;
	}

	UE_LOG(LogSharedCrosshair, Verbose, TEXT("Saved crosshair profiles to '%s'."), *FilePath);
	return true;
}

bool UCrosshairProfileSubsystem::EnsureProfileExists()
{
	if (Profiles.Num() > 0)
	{
		return true;
	}

	const FString ProfileName = GetDefaultProfileName();
	Profiles.Add(ProfileName, MakeDefaultProfile(ProfileName));
	SelectedProfileName = ProfileName;
	bDirty = true;

	return true;
}

bool UCrosshairProfileSubsystem::SelectFallbackProfile()
{
	// A profile is created from DefaultProfile only when none remain; otherwise an existing one is selected.
	if (!EnsureProfileExists())
	{
		return false;
	}

	SelectedProfileName = GetAllProfileNames()[0];
	bDirty = true;

	OnSelectedProfileChanged.Broadcast(FName(*SelectedProfileName), Profiles[SelectedProfileName]);
	return true;
}

FCrosshairProfile UCrosshairProfileSubsystem::MakeDefaultProfile(const FString& ProfileName) const
{
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	FCrosshairProfile Profile = Settings ? Settings->DefaultProfile : FCrosshairProfile();
	Profile.ProfileName = FName(*ProfileName);
	Profile.Sanitize();
	return Profile;
}

FString UCrosshairProfileSubsystem::GetDefaultProfileName() const
{
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	FString ProfileName;
	if (Settings && TryNormalizeProfileName(Settings->DefaultProfile.ProfileName.ToString(), ProfileName))
	{
		return ProfileName;
	}

	// The template's name is editable and may be invalid, but the first profile still needs a valid name.
	return TEXT("Default");
}

bool UCrosshairProfileSubsystem::ResetProfilesToDefaultAndFlush(const TCHAR* Reason)
{
	UE_LOG(
		LogSharedCrosshair,
		Warning,
		TEXT("Crosshair profile file could not be loaded because %s. Resetting it to a default profile."),
		Reason
	);

	Profiles.Reset();
	SelectedProfileName.Reset();

	bLoaded = true;
	bDirty = false;

	if (!EnsureProfileExists())
	{
		return false;
	}

	return FlushProfiles();
}

bool UCrosshairProfileSubsystem::TryNormalizeProfileName(const FString& InProfileName, FString& OutProfileName) const
{
	OutProfileName = InProfileName;
	OutProfileName.TrimStartAndEndInline();

	FText Error;
	if (!IsValidProfileNameFormat(OutProfileName, Error))
	{
		UE_LOG(LogSharedCrosshair, Warning, TEXT("Rejected crosshair profile name '%s': %s"), *OutProfileName, *Error.ToString());
		return false;
	}

	return true;
}

bool UCrosshairProfileSubsystem::IsValidProfileNameFormat(const FString& ProfileName, FText& OutError) const
{
	if (ProfileName.IsEmpty())
	{
		OutError = LOCTEXT("ProfileNameEmpty", "Enter a name.");
		return false;
	}

	const int32 MaxProfileNameLength = GetMaxProfileNameLength();
	if (ProfileName.Len() > MaxProfileNameLength)
	{
		OutError = FText::Format(LOCTEXT("ProfileNameTooLong", "{0} characters max."), MaxProfileNameLength);
		return false;
	}

	// ASCII letters and digits only: names are JSON keys and FNames, and are shown as plain text.
	for (const TCHAR Character : ProfileName)
	{
		if (Character > 127 || !FChar::IsAlnum(Character))
		{
			OutError = LOCTEXT("ProfileNameCharacters", "Letters and numbers only.");
			return false;
		}
	}

	// FName treats "None" as no name, so a profile called that could not be stored.
	if (ProfileName.Equals(TEXT("None"), ESearchCase::IgnoreCase))
	{
		OutError = LOCTEXT("ProfileNameNone", "This name is reserved.");
		return false;
	}

	return true;
}

bool UCrosshairProfileSubsystem::ValidateProfileName(const FString& ProfileName, const FString& IgnoredProfileName, FText& OutError) const
{
	OutError = FText::GetEmpty();

	const FString TrimmedProfileName = ProfileName.TrimStartAndEnd();
	if (!IsValidProfileNameFormat(TrimmedProfileName, OutError))
	{
		return false;
	}

	// Unchanged rename, including a change of case only: nothing to confirm, and no error to show.
	if (!IgnoredProfileName.IsEmpty() && TrimmedProfileName.Equals(IgnoredProfileName, ESearchCase::IgnoreCase))
	{
		return false;
	}

	if (TrimmedProfileName.Equals(GetDefaultProfileName(), ESearchCase::IgnoreCase))
	{
		OutError = LOCTEXT("ProfileNameReserved", "This name is reserved.");
		return false;
	}

	// Profile keys compare without case, so "Sniper1" and "sniper1" collide.
	if (Profiles.Contains(TrimmedProfileName))
	{
		OutError = LOCTEXT("ProfileNameTaken", "Name already used.");
		return false;
	}

	if (IgnoredProfileName.IsEmpty() && Profiles.Num() >= GetMaxProfileCount())
	{
		OutError = FText::Format(LOCTEXT("ProfileLimitReached", "{0} profiles max."), GetMaxProfileCount());
		return false;
	}

	return true;
}

bool UCrosshairProfileSubsystem::FlushProfilesIfImmediate()
{
	if (!ShouldFlushProfilesImmediately())
	{
		return true;
	}

	return FlushProfiles();
}

bool UCrosshairProfileSubsystem::ShouldFlushProfilesImmediately() const
{
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	return !Settings || Settings->ProfileFlushMode == ECrosshairProfileFlushMode::Immediate;
}

FString UCrosshairProfileSubsystem::GetConfiguredProfilesFilePath() const
{
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	if (!Settings)
	{
		return FPaths::Combine(FPlatformProcess::UserSettingsDir(), FApp::GetProjectName(), TEXT("SharedCrosshair"), DefaultProfileFileName);
	}

	const FString RelativePath = NormalizeRelativeProfilePath(Settings->RelativeProfileFilePath);

	if (Settings->ProfileStorageLocation == ECrosshairProfileStorageLocation::ProjectSaved)
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), RelativePath);
	}

	return FPaths::Combine(FPlatformProcess::UserSettingsDir(), FApp::GetProjectName(), RelativePath);
}

int32 UCrosshairProfileSubsystem::GetMaxProfileCount() const
{
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	return Settings ? FMath::Max(1, Settings->MaxProfileCount) : 32;
}

int32 UCrosshairProfileSubsystem::GetMaxProfileNameLength() const
{
	const USharedCrosshairSettings* Settings = GetDefault<USharedCrosshairSettings>();
	return Settings ? FMath::Max(1, Settings->MaxProfileNameLength) : 32;
}

#undef LOCTEXT_NAMESPACE
