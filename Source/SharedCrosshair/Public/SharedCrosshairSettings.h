// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CrosshairProfile.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPtr.h"
#include "SharedCrosshairSettings.generated.h"

class UMaterialInterface;

/** Base directory used by the crosshair profile storage file. */
UENUM(BlueprintType)
enum class ECrosshairProfileStorageLocation : uint8
{
	UserSettings UMETA(DisplayName = "User Settings Directory"),
	ProjectSaved UMETA(DisplayName = "Project Saved Directory")
};

/** Disk write policy used after crosshair profile changes. */
UENUM(BlueprintType)
enum class ECrosshairProfileFlushMode : uint8
{
	Immediate UMETA(DisplayName = "Immediate"),
	Deferred UMETA(DisplayName = "Deferred")
};

/** Project-level developer settings for Shared Crosshair rendering and profile storage. */
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Shared Crosshair"))
class SHAREDCROSSHAIR_API USharedCrosshairSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	USharedCrosshairSettings();

	/** Enables the saved profile subsystem and JSON profile file storage. Disable this when the game owns crosshair settings itself. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Profiles Storage")
	bool bEnableProfileStorage = true;

	/** Controls when profile changes are written to disk. Immediate is safer; Deferred batches writes until FlushProfiles or subsystem shutdown. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Profiles Storage", meta=(EditCondition="bEnableProfileStorage"))
	ECrosshairProfileFlushMode ProfileFlushMode = ECrosshairProfileFlushMode::Immediate;
	
	/** Determines the base location used to store crosshair profile data. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Profiles Storage", meta=(EditCondition="bEnableProfileStorage"))
	ECrosshairProfileStorageLocation ProfileStorageLocation = ECrosshairProfileStorageLocation::UserSettings;

	/** Relative path used under the selected base storage directory. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Profiles Storage", meta=(EditCondition="bEnableProfileStorage"))
	FString RelativeProfileFilePath = TEXT("CrosshairProfiles.json");
	
	/** Maximum number of profiles that can be stored. NOTE : Reducing these limits may discard existing saved profiles */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Profiles Storage", meta=(EditCondition="bEnableProfileStorage", ClampMin="1", ClampMax="256", UIMin="1", UIMax="64"))
	int32 MaxProfileCount = 32;

	/** Maximum number of characters allowed for a profile name. NOTE : Reducing these limits may discard existing saved profiles */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Profiles Storage", meta=(EditCondition="bEnableProfileStorage", ClampMin="1", ClampMax="128", UIMin="1", UIMax="64"))
	int32 MaxProfileNameLength = 10;

	/** Factory crosshair used by Reset and for the profile created when none exist; that profile takes this ProfileName. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Default Profile")
	FCrosshairProfile DefaultProfile;

	/** Default spread amount used when SetCrosshairCurrentSpreadPercent converts a 0-1 ratio into a pixel spread amount. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Dynamic Spread", meta=(ClampMin="0", ClampMax="20", UIMin="0", UIMax="20"))
	int32 DefaultMaxDynamicSpreadAmount = 5;
	
	/** Do not change unless you are replacing the plugin materials ! */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Materials")
	TSoftObjectPtr<UMaterialInterface> BarsMaterial;

	/** Do not change unless you are replacing the plugin materials ! */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Materials")
	TSoftObjectPtr<UMaterialInterface> DotMaterial;

	/** Do not change unless you are replacing the plugin materials ! */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Materials")
	TSoftObjectPtr<UMaterialInterface> CircleMaterial;
};
