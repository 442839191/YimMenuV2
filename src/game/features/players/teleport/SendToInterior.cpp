#include "game/backend/Self.hpp"
#include "game/commands/PlayerCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "types/script/globals/GlobalPlayerBD.hpp"
#include "types/script/ScriptEvent.hpp"

namespace YimMenu::Features
{
	static std::vector<std::pair<int, const char*>> g_Interiors = {
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ARMORY_TRUCK_1, "MOC"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_CASINO, "赌场"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_CASINO_APT, "赌场顶层公寓"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ARCADE_DAVIS, "游戏厅（Davis）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ARCADE_GRAPESEED, "游戏厅（Grapeseed）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ARCADE_LA_MESA, "游戏厅（La Mesa）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ARCADE_PALETO_BAY, "游戏厅（Paleto Bay）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ARCADE_ROCKFORD_HILLS, "游戏厅（Rockford Hills）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ARCADE_WEST_VINEWOOD, "游戏厅（West Vinewood）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_CASINO_NIGHTCLUB, "音乐吧"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_AUTO_SHOP_BURTON, "改装铺（Burton）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_AUTO_SHOP_LA_MESA, "改装铺（La Mesa）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_AUTO_SHOP_MISSION_ROW, "改装铺（Mission Row）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_AUTO_SHOP_RANCHO, "改装铺（Rancho）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_AUTO_SHOP_STRAWBERRY, "改装铺（Strawberry）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_CAR_MEET, "车友会"}, // requires players to have been there at least once on their own
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_FIXER_HQ_HAWICK, "事务所（Hawick）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_FIXER_HQ_ROCKFORD, "事务所（Rockford）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_FIXER_HQ_SEOUL, "事务所（Little Seoul）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_FIXER_HQ_VESPUCCI, "事务所（Vespucci）"},
	 // {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ACID_LAB, "Acid Lab"}, stuck in black screen
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_JUGGALO_HIDEOUT, "怪人屋"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_SALVAGE_YARD_LA_PUERTA, "回收站（La Puerta）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_SALVAGE_YARD_MURIETTA_HEIGHTS, "回收站（Murietta Heights）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_SALVAGE_YARD_PALETO_BAY, "回收站（Paleto Bay）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_SALVAGE_YARD_SANDY_SHORES, "回收站（Sandy Shores）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_SALVAGE_YARD_STRAWBERRY, "回收站（Strawberry）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_BAIL_OFFICE_DAVIS, "保释事务所（Davis）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_BAIL_OFFICE_DEL_PERRO, "保释事务所（Del Perro）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_BAIL_OFFICE_MISSION_ROW, "保释事务所（Mission Row）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_BAIL_OFFICE_PALETO_BAY, "保释事务所（Paleto Bay）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_BAIL_OFFICE_WEST_VINEWOOD, "保释事务所（West Vinewood）"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_HACKER_DEN, "服装厂"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_FIELD_HANGAR, "野外机库"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_SMALL_BUSINESS_CAR_WASH, "洗车行"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_SMALL_BUSINESS_WEED_SHOP, "大麻店"},
	    {(int)eSimpleInteriorIndex::SIMPLE_INTERIOR_SMALL_BUSINESS_HELI_TOURS, "直升机观光"},

	};

	static ListCommand _SelectedInterior{"sendtointeriorindex", "传送到室内索引", "要将玩家传送到的室内索引", g_Interiors, (int)eSimpleInteriorIndex::SIMPLE_INTERIOR_ARMORY_TRUCK_1};

	class SendToInterior : public PlayerCommand
	{
		using PlayerCommand::PlayerCommand;

		virtual void OnCall(Player player) override
		{
			OnCall(std::vector{player});
		}

		virtual void OnCall(const std::vector<Player>& players) override
		{
			SCRIPT_EVENT_SEND_TO_INTERIOR message;
			message.Interior = _SelectedInterior.GetState();
			message.EnterOwnerInterior = true;
			message.GoonsOnly = false;
			message.InstanceId = 0;
			message.SubInstanceId = -1;
			message.Owner = Self::GetPlayer().GetId();
			message.Distance = 99999;
			message.Position = {0, 0, 0};
			for (auto& player : players)
				message.SetPlayer(player.GetId());
			message.Send();
		}
	};

	static SendToInterior _SendToInterior{"sendtointerior", "传送到室内", "将该玩家传送到选中的室内"};
}