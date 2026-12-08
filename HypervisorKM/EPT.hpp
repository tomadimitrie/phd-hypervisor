#pragma once

#include "Common/Utils.hpp"

namespace Ept {
	union Eptp {
		u64 All;
		struct {
			u64 memoryType : 3 = 6;
			u64 pageWalkLength : 3 = 3;
			u64 dirtyAndAccessedEnabled : 1 = 1;
			u64 reserved0 : 5 = 0;
			u64 pml4Address : 36;
			u64 reserved1 : 16 = 0;
		} Fields;
	};
	static_assert(sizeof(Eptp) == sizeof(u64));

	union Pml4E {
		u64 All;
		struct {
			u64 read : 1;
			u64 write : 1;
			u64 execute : 1;
			u64 reserved0 : 5 = 0;
			u64 accessed : 1 = 0;
			u64 ignored0 : 1 = 0;
			u64 executeForUser : 1 = 0;
			u64 ignored1 : 1 = 0;
			u64 physicalAddress : 36;
			u64 reserved1 : 4 = 0;
			u64 ignored2 : 12 = 0;
		} Fields;
	};
	static_assert(sizeof(Pml4E) == sizeof(u64));

	union Pdpte {
		u64 All;
		struct {
			u64 read : 1;
			u64 write : 1;
			u64 execute : 1;
			u64 reserved0 : 5 = 0;
			u64 accessed : 1 = 0;
			u64 ignored0 : 1 = 0;
			u64 executeForUser : 1 = 0;
			u64 ignored1 : 1 = 0;
			u64 physicalAddress : 36;
			u64 reserved1 : 4 = 0;
			u64 ignored2 : 12 = 0;
		} Fields;
	};
	static_assert(sizeof(Pdpte) == sizeof(u64));

	union Pde {
		u64 All;
		struct {
			u64 read : 1;
			u64 write : 1;
			u64 execute : 1;
			u64 reserved0 : 5 = 0;
			u64 accessed : 1 = 0;
			u64 ignored0 : 1 = 0;
			u64 executeForUser : 1 = 0;
			u64 ignored1 : 1 = 0;
			u64 physicalAddress : 36;
			u64 reserved1 : 4 = 0;
			u64 ignored2 : 12 = 0;
		} Fields;
	};
	static_assert(sizeof(Pde) == sizeof(u64));

	union Pte {
		u64 All;
		struct {
			u64 read : 1;
			u64 write : 1;
			u64 execute : 1;
			u64 eptMemoryType : 3 = 6;
			u64 ignorePat : 1 = 0;
			u64 ignored0 : 1 = 0;
			u64 accessed : 1 = 0;
			u64 dirty : 1 = 0;
			u64 executeForUser : 1 = 0;
			u64 ignored1 : 1 = 0;
			u64 physicalAddress : 36;
			u64 reserved1 : 4 = 0;
			u64 ignored2 : 11 = 0;
			u64 suppressVe : 1 = 0;
		} Fields;
	};
	static_assert(sizeof(Pte) == sizeof(u64));
	
	Expected<void> CheckFeatures();
	
	enum MemoryType : u8 {
		Uncacheable = 0,
		WriteCombining = 1,
		WriteThrough = 4,
		WriteProtected = 5,
		WriteBack = 6,
	};
	
	struct MtrrRange {
		Range<u64> bounds;
		MemoryType memoryType;
	};
	
	class MtrrMap {
	public:
		static constexpr u32 g_maxVariableRanges = 10;
		
		constexpr MtrrMap() = default;
		
		[[nodiscard]] static Expected<MtrrMap> Read();
		
	private:
		MemoryType defaulMemoryType = MemoryType::Uncacheable;
		MtrrRange ranges[g_maxVariableRanges]{};
		u32 count = 0;
	};
}
