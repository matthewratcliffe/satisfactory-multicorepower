#pragma once
#include "Modules/ModuleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMulticore, Log, All);

namespace Multicore
{
    /** Production layout. Experiment 1 can lower this via MulticoreConfig. UI numbers 01-16 map to indices 0-15. */
    constexpr int32 NumCores = 16;
    constexpr int32 SchemaVersion = 1;
    constexpr int32 MaxSpansPerBox = 1;
    /**
     * Rule: a wall outlet carrying a multicore trunk accepts exactly ONE more, two in total (one in, one out),
     * whatever number of ordinary wires the outlet supports. Ordinary wires never count towards this limit,
     * and the limit applies to the whole outlet, including both faces of a double outlet.
     */
    constexpr int32 MaxSpansPerOutlet = 2;
}

class FMultiCorePowerModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override;
    virtual bool IsGameModule() const override { return true; }
};
