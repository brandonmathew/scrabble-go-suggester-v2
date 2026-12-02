#pragma once
// v2 shim: the product's license_manager.cpp logs through the
// SGLOG* macros from its old sg_sdk.hpp. In v2 every layer
// logs through the one structured file logger, so the macros
// route there.
#include "resolver.hpp"

#define SGLOGI(...) ::lab::LabFileLogger::Get().Write("INFO", __VA_ARGS__)
#define SGLOGW(...) ::lab::LabFileLogger::Get().Write("WARN", __VA_ARGS__)
#define SGLOGE(...) ::lab::LabFileLogger::Get().Write("ERROR", __VA_ARGS__)
