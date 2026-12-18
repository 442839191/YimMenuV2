#include "core/commands/LoopedCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "game/pointers/Pointers.hpp"

namespace YimMenu::Features
{
	static std::vector<std::pair<int, const char*>> g_RegionCodes = {
	    {0, "独联体"},
	    {1, "南美洲"},
	    {2, "美东"},
	    {3, "欧洲"},
	    {4, "中国"},
	    {5, "澳大利亚"},
	    {6, "美西"},
	    {7, "日本"},
	    {8, "未知"},
	};

	static ListCommand _SpoofedRegion{"mmregion", "匹配地区", "要伪装的匹配地区", g_RegionCodes, 0};

	class SpoofMatchmakingRegion : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		int m_OldRegion;

		virtual void OnEnable() override
		{
			m_OldRegion = *Pointers.RegionCode;
		}

		virtual void OnTick() override
		{
			*Pointers.RegionCode = _SpoofedRegion.GetState();
		}

		virtual void OnDisable() override
		{
			*Pointers.RegionCode = m_OldRegion;
		}
	};

	static SpoofMatchmakingRegion _SpoofMatchmakingRegion{"spoofmmregion", "伪装匹配地区", "将匹配地区更改为指定值"};
}