// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CrosshairProfile.h"
#include "CrosshairProfileSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCrosshairProfileSavedDelegate, const FCrosshairProfile&, Profile);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCrosshairProfileDeletedDelegate, FName, ProfileName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCrosshairSelectedProfileChangedDelegate, FName, ProfileName, const FCrosshairProfile&, Profile);

/** Game instance subsystem that owns crosshair profile storage, selection, and persistence. */
UCLASS()
class SHAREDCROSSHAIR_API UCrosshairProfileSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Called after a profile is saved to the in-memory profile store. */
	UPROPERTY(BlueprintAssignable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	FCrosshairProfileSavedDelegate OnProfileSaved;

	/** Called after a profile is removed from the in-memory profile store. */
	UPROPERTY(BlueprintAssignable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	FCrosshairProfileDeletedDelegate OnProfileDeleted;

	/** Called when the selected profile name changes. */
	UPROPERTY(BlueprintAssignable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	FCrosshairSelectedProfileChangedDelegate OnSelectedProfileChanged;

	/** Loads profiles if needed and ensures at least one profile exists. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool InitializeProfiles();

	/** Reloads the profile store from disk and replaces the current in-memory data. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool ReloadProfiles();

	/** Writes the current in-memory profiles map store to disk. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool FlushProfiles();

	/** Returns the resolved JSON file path used by the profile store. */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Profile Subsystem")
	FString GetProfilesFilePath() const;

	/** Saves or overwrites a profile in memory using its ProfileName. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool SaveProfile(const FCrosshairProfile& Profile);

	/** Creates a profile as a copy of the selected one and selects it. Fails if the name is taken or the profile limit is reached. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool CreateProfile(const FString& ProfileName);

	/** Loads a profile from memory by name. */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool LoadProfile(const FString& ProfileName, FCrosshairProfile& OutProfile) const;

	/** Returns true when a profile with the given name exists in memory. */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool HasProfile(const FString& ProfileName) const;

	/**
	 * Checks a name typed by the player for a new or renamed profile, returning a short reason when it is refused.
	 * Pass the profile's current name as IgnoredProfileName when renaming, or leave it empty when creating.
	 */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool ValidateProfileName(const FString& ProfileName, const FString& IgnoredProfileName, FText& OutError) const;

	/** Deletes a profile from memory by name. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool DeleteProfile(const FString& ProfileName);

	/** Renames an existing profile without changing its crosshair settings. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool RenameProfile(const FString& OldProfileName, const FString& NewProfileName);

	/** Resets an existing profile to the settings' DefaultProfile values while keeping its profile name. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool ResetProfileToDefault(const FString& ProfileName);

	/** Returns all profile names currently loaded in memory. */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Profile Subsystem")
	TArray<FString> GetAllProfileNames() const;

	/** Sets the selected profile by name when that profile exists. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool SetSelectedProfileName(const FString& ProfileName);

	/** Gets the currently selected profile name. */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool GetSelectedProfileName(FString& OutProfileName) const;

	/** Loads the currently selected profile from memory. */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool LoadSelectedProfile(FCrosshairProfile& OutProfile) const;

	/** Returns the selected profile, or the settings' DefaultProfile when no selected profile can be loaded. */
	UFUNCTION(BlueprintPure, Category="Shared Crosshair|Crosshair Profile Subsystem")
	FCrosshairProfile GetSelectedProfileOrDefault() const;

	/** Resets the selected profile to the settings' DefaultProfile values while keeping its profile name. */
	UFUNCTION(BlueprintCallable, Category="Shared Crosshair|Crosshair Profile Subsystem")
	bool ResetSelectedProfileToDefault();

private:
	bool LoadProfilesFromDisk();
	bool SaveProfilesToDisk() const;
	bool EnsureProfileExists();
	bool SelectFallbackProfile();
	FCrosshairProfile MakeDefaultProfile(const FString& ProfileName) const;
	FString GetDefaultProfileName() const;
	bool ResetProfilesToDefaultAndFlush(const TCHAR* Reason);
	bool TryNormalizeProfileName(const FString& InProfileName, FString& OutProfileName) const;
	bool IsValidProfileNameFormat(const FString& ProfileName, FText& OutError) const;
	bool FlushProfilesIfImmediate();
	bool ShouldFlushProfilesImmediately() const;
	FString GetConfiguredProfilesFilePath() const;
	int32 GetMaxProfileCount() const;
	int32 GetMaxProfileNameLength() const;

	TMap<FString, FCrosshairProfile> Profiles;
	FString SelectedProfileName;
	bool bLoaded = false;
	bool bDirty = false;
};
