#include "MulticorePower.h"

DEFINE_LOG_CATEGORY(LogMulticore);

void FMultiCorePowerModule::StartupModule()
{
    UE_LOG(LogMulticore, Log, TEXT("MultiCore Power loaded (schema %d, %d cores)"), Multicore::SchemaVersion, Multicore::NumCores);
}

IMPLEMENT_GAME_MODULE(FMultiCorePowerModule, MultiCorePower);
