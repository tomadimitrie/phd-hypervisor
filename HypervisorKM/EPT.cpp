#include "EPT.hpp"

#include "CPU.hpp"
#include "Logging.hpp"

namespace {
	using namespace Cpu::Registers;
	
	Expected<Ept::MemoryType> ToMemoryType(
		_In_ const u64 Raw
	) {
		using enum Ept::MemoryType;
		
		switch (static_cast<Ept::MemoryType>(Raw)) {
			case Uncacheable:
			case WriteCombining:
			case WriteThrough:
			case WriteProtected:
			case WriteBack:
				return Ok(static_cast<Ept::MemoryType>(Raw));
		}
		return Err(STATUS_INVALID_PARAMETER);
	}
	
	Expected<Ept::MtrrRange> DecodeVariableRange(
		_In_ const Ia32MtrrPhysBase Base,
		_In_ const Ia32MtrrPhysMask Mask
	) {
		const u64 base = static_cast<u64>(Base.Fields.pageFrameNumber) << PAGE_SHIFT;
		const u64 mask = static_cast<u64>(Mask.Fields.pageFrameNumber) << PAGE_SHIFT;
		
		ULONG lowestBit = 0;
		if (!_BitScanForward64(&lowestBit, mask)) {
			return Err(STATUS_NOT_SUPPORTED);
		}
		
		TRY_ASSIGN(const auto type, ToMemoryType(Base.Fields.type));
		
		const u64 first = base & mask;
		const u64 size = 1ULL << lowestBit;
		
		return Ok(Ept::MtrrRange{
			.bounds = {
				.first = first,
				.last = first + size - 1,
			},
			.memoryType = type,
		});
	}
}

namespace Ept {
	Expected<void> CheckFeatures() {
		using Cpu::Registers::MsrAddress;
		using Cpu::Vmx::CanSetControls;
		
		if (
			!CanSetControls(VMCS::PrimaryControls::ActivateSecondaryControls, MsrAddress::Ia32VmxProcBasedControls) ||
			!CanSetControls(VMCS::SecondaryControls::EnableEpt, MsrAddress::Ia32VmxProcBasedControls2)
		) {
			HvFail("EPT not supported");
			return Err(STATUS_NOT_SUPPORTED);
		}
		
		const auto caps = Cpu::Registers::Ia32VmxEptVpidCap::Read();
		
		const struct {
			bool supported;
			const char* name;
		} requirements[] = {
			{ .supported = caps.Fields.pageWalkLength4 != 0, .name = "4-level page walk" },
			{ .supported = caps.Fields.memoryTypeWriteBack != 0, .name = "write-back paging structures" },
			{ .supported = caps.Fields.pde2MbPages != 0, .name = "2 MB pages" },
		};
		
		for (const auto& [supported, name] : requirements) {
			if (!supported) {
				HvFail("%s not supported", name);
				return Err(STATUS_NOT_SUPPORTED);
			}
		}
		
		return Ok();
	}

	Expected<MtrrMap> MtrrMap::Read() {
		using namespace Cpu::Registers;
		
		const auto capabilities = Ia32MtrrCapabilities::Read();
		const auto defType = Ia32MtrrDefType::Read();
		
		if (!defType.Fields.mtrrEnable) {
			HvFail("MTRR not enabled");
			return Err(STATUS_NOT_SUPPORTED);
		}
		
		const auto variableCount = static_cast<u32>(capabilities.Fields.variableRangeCount);
		if (variableCount > g_maxVariableRanges) {
			HvFail("Got %u variable ranges, but only %u are supported", variableCount, g_maxVariableRanges);
			return Err(STATUS_NOT_SUPPORTED);
		}
		
		MtrrMap map{};
		TRY_ASSIGN(map.defaulMemoryType, ToMemoryType(defType.Fields.defaultMemoryType));
		
		for (u32 i = 0; i < variableCount; i += 1) {
			const auto mask = Ia32MtrrPhysMask::Read(i);
			if (!mask.Fields.valid) {
				continue;
			}
			auto& range = map.ranges[map.count];
			TRY_ASSIGN(range, DecodeVariableRange(
				Ia32MtrrPhysBase::Read(i),
				mask
			));
			HvInfo("MTRR %u: 0x%llx - 0x%llx type %u",
				i, range.bounds.first, range.bounds.last, static_cast<u32>(range.memoryType)
			);
			map.count += 1;
		}
		HvInfo("MTRR: %u variable ranges, %u parsed, default type %u", variableCount, map.count, static_cast<u32>(map.defaulMemoryType));
		return Ok(map);
	}
}
