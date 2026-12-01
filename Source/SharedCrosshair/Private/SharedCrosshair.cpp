// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedCrosshair.h"
#include "SharedCrosshairLog.h"

DEFINE_LOG_CATEGORY(LogSharedCrosshair);

#define LOCTEXT_NAMESPACE "FSharedCrosshairModule"

void FSharedCrosshairModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FSharedCrosshairModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FSharedCrosshairModule, SharedCrosshair)
