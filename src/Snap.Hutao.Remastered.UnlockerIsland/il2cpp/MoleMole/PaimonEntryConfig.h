#pragma once

#include <cstddef>

#include "../Il2CppString.h"
#include "PaimonBeyondListType.h"
#include "PaimonEntryCategory.h"
#include "PaimonEntryType.h"
#include "PaimonTeyvatListType.h"

namespace MoleMole
{
#pragma pack(push, 8)
	struct PaimonEntryConfig
	{
		PaimonEntryType entryType;
		Il2CppString* titleTextMapID;
		void* icon; // UnityEngine.Sprite
		PaimonEntryCategory category;
		PaimonEntryCategory showCategory;
		PaimonTeyvatListType teyvatList;
		PaimonBeyondListType beyondList;
	};
#pragma pack(pop)

	static_assert(offsetof(PaimonEntryConfig, entryType) == 0x00);
	static_assert(offsetof(PaimonEntryConfig, titleTextMapID) == 0x08);
	static_assert(offsetof(PaimonEntryConfig, icon) == 0x10);
	static_assert(offsetof(PaimonEntryConfig, showCategory) == 0x1C);
	static_assert(offsetof(PaimonEntryConfig, teyvatList) == 0x20);
    static_assert(sizeof(PaimonEntryConfig) == 0x28);
} /* MoleMole */
