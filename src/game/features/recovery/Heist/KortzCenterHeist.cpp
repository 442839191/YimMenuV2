#include "core/commands/Command.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "game/gta/Stats.hpp"
#include "game/gta/ScriptGlobal.hpp"
#include "game/gta/ScriptLocal.hpp"
#include "game/gta/Scripts.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "game/gta/Natives.hpp"
#include "game/backend/Self.hpp"

namespace YimMenu::Features
{
	namespace KortzCenterHeist
	{
		// --- Primary Target ---
		static std::vector<std::pair<int, const char*>> kortzCenterTargets = {
		    {0, "La Dernière Débauche"},
		    {1, "Hare Oneself Think"},
		    {2, "The Downfall Rome"},
		    {3, "Brother Brother"},
		    {4, "A Cast Characters"},
		    {5, "Gone To Seed"},
		    {6, "True Love"},
		    {7, "Breathless"},
		    {8, "Consumato"},
		    {9, "I Hear Voices"},
		    {10, "Winter, Nowhere in Particular"},
		    {11, "The Girl With Pearl Necklace"},
		    {12, "Chat on Fruit"},
		    {13, "Pumpkin"},
		    {14, "Twindifference"},
		    {15, "Stacks Study V"},
		    {16, "I, Fruit"},
		    {17, "To Beat About Bush"},
		    {18, "In Excess of Success"},
		    {19, "Juiced"},
		    {20, "A Winding Road Home"},
		    {21, "Teckels"},
		    {22, "Trust"},
		    {23, "Until Death"},
		    {24, "What Melons?"},
		    {25, "The Outcome Endeavour"},
		    {26, "Mi O Melee"}
		};
		static ListCommand _KortzCenterPrimaryTarget{"kortzcenterheistprimarytarget", "主要目标", "主要目标", kortzCenterTargets, 0};

		static BoolCommand _KortzCenterHardMode{"kortzcenterheisthardmode", "困难模式", "启用困难模式", true};

		// --- Preps ---
		static BoolCommand _KortzCenterGuardRoutes{"kortzcenterheistguardroutes", "守卫路线", "守卫路线", true};
		static BoolCommand _KortzCenterGlassCutter{"kortzcenterheistglasscutter", "玻璃刀", "玻璃刀", true};
		static BoolCommand _KortzCenterPowerDrills{"kortzcenterheistpowerdrills", "电钻", "电钻", true};
		static BoolCommand _KortzCenterEMPCharges{"kortzcenterheistempcharges", "EMP 炸药", "EMP 炸药", true};
		static BoolCommand _KortzCenterScopeOut{"kortzcenterheistscopeout", "踩点", "踩点 Kortz Center", true};
		static BoolCommand _KortzCenterAlphaMail{"kortzcenterheistalphamail", "Alpha Mail 伪装", "Alpha Mail 伪装", true};
		static BoolCommand _KortzCenterHazmat{"kortzcenterheisthazmat", "防化服", "防化服", true};
		static BoolCommand _KortzCenterStaffKeycard{"kortzcenterheiststaffkeycard", "员工钥匙卡", "员工钥匙卡", true};
		static BoolCommand _KortzCenterTacticalEquip{"kortzcenterheisttacticalequip", "战术装备", "战术装备", true};
		static BoolCommand _KortzCenterHackingDevice{"kortzcenterheisthackingdevice", "黑客设备", "黑客设备", true};
		static BoolCommand _KortzCenterAccessCode{"kortzcenterheistaccesscode", "门禁密码", "门禁密码", true};
		static BoolCommand _KortzCenterUnmarkedWeapons{"kortzcenterheistunmarkedweapons", "无标记武器", "无标记武器", true};
		static BoolCommand _KortzCenterCaracara{"kortzcenterheistcaracara", "装甲 Caracara", "装甲 Caracara", true};
		static BoolCommand _KortzCenterAnnihilator{"kortzcenterheistannihilator", "隐形 Annihilator", "隐形 Annihilator", true};
		static BoolCommand _KortzCenterManchez{"kortzcenterheistmanchez", "Manchez", "Manchez", true};
		static BoolCommand _KortzCenterGuardShipments{"kortzcenterheistguardshipments", "守卫货物", "守卫货物", true};

		// --- Scoping ---
		static BoolCommand _KortzCenterScopeSecondary{"kortzcenterheistscopesecondary", "次要目标", "踩点次要目标", true};
		static BoolCommand _KortzCenterScopePOI{"kortzcenterheistscopepoi", "兴趣点", "踩点兴趣点", true};

		// --- In-Heist Shortcuts ---
		class SkipFingerprint : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
					*ScriptLocal(thread, 26866).As<int*>() = 5;
			}
		};

		class SkipSignalNodes : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
					*ScriptLocal(thread, 27914).As<int*>() = 5;
			}
		};

		class SkipDataCrack : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
				{
					for (int i = 0; i <= 7; i++)
						*ScriptLocal(thread, 1388).At(i, 4).As<int*>() = 1;
				}
			}
		};

		class CutGlass : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
				{
					for (int i = 0; i <= 4; i++)
						*ScriptLocal(thread, 32855).At(i, 13).At(3).As<float*>() = 100.0f;
				}
			}
		};

		class DisableLaserGrid : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
				{
					*ScriptLocal(thread, 70416).As<int*>() = *ScriptLocal(thread, 70416).As<int*>() | (1 << 22);
					*ScriptGlobal(1935711).As<int*>() |= 1;
				}
			}
		};

		class TakePrimaryTarget : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
					*ScriptLocal(thread, 29355).At(11).As<int*>() = 10;
			}
		};

		class TakeSecondaryTarget : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
				{
					*ScriptLocal(thread, 29355).At(11).As<int*>() = 3;
					PAD::SET_CONTROL_VALUE_NEXT_FRAME(0, 219, 1.0);
				}
			}
		};

		class AutoEnterPcAccessCode : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
				{
					for (int i = 0; i <= 2; i++)
					{
						*ScriptLocal(thread, 32818).At(1).At(i, 2).At(1).As<int*>() = 0;
						ScriptMgr::Yield(100ms);
						PAD::SET_CONTROL_VALUE_NEXT_FRAME(0, 237, 1.0);
					}
				}
			}
		};

		class DisableCameras : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_v3"_J))
					*ScriptLocal(thread, 70176).At(0, 295).At(237).At(0, 1).As<int*>() = *ScriptLocal(thread, 70176).At(0, 295).At(237).At(0, 1).As<int*>() | (1 << 21);
			}
		};

		// --- Setup ---
		class Setup : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				int robberyProg = -1;
				int generalBits = -1;

				if (!_KortzCenterGuardRoutes.GetState())
				{
					robberyProg &= ~(1 << 11);
					generalBits &= ~(1 << 5);
				}

				if (!_KortzCenterGlassCutter.GetState())
				{
					robberyProg &= ~(1 << 13);
					generalBits &= ~(1 << 6);
				}

				if (!_KortzCenterPowerDrills.GetState())
				{
					robberyProg &= ~(1 << 14);
					generalBits &= ~(1 << 7);
				}

				if (!_KortzCenterEMPCharges.GetState())
				{
					robberyProg &= ~(1 << 15);
					generalBits &= ~(1 << 8);
				}

				if (!_KortzCenterUnmarkedWeapons.GetState())
				{
					robberyProg &= ~(1 << 7);
					generalBits &= ~((1 << 9) | (1 << 10) | (1 << 11));
				}

				if (!_KortzCenterManchez.GetState())
				{
					robberyProg &= ~(1 << 10);
					generalBits &= ~((1 << 17) | (1 << 18) | (1 << 19) | (1 << 20));
				}

				if (!_KortzCenterScopeOut.GetState()) robberyProg &= ~(1 << 0);
				if (!_KortzCenterAlphaMail.GetState()) robberyProg &= ~(1 << 1);
				if (!_KortzCenterHazmat.GetState()) robberyProg &= ~(1 << 2);
				if (!_KortzCenterStaffKeycard.GetState()) robberyProg &= ~(1 << 3);
				if (!_KortzCenterTacticalEquip.GetState()) robberyProg &= ~(1 << 4);
				if (!_KortzCenterHackingDevice.GetState()) robberyProg &= ~(1 << 5);
				if (!_KortzCenterAccessCode.GetState()) robberyProg &= ~(1 << 6);
				if (!_KortzCenterCaracara.GetState()) robberyProg &= ~(1 << 8);
				if (!_KortzCenterAnnihilator.GetState()) robberyProg &= ~(1 << 9);
				if (!_KortzCenterHardMode.GetState()) generalBits &= ~(1 << 28);
				if (!_KortzCenterGuardShipments.GetState()) robberyProg &= ~((1 << 12) | (1 << 31));

				int scopingBS = _KortzCenterScopeSecondary.GetState() ? -1 : 0;
				int poiBS = _KortzCenterScopePOI.GetState() ? -1 : 0;

				Stats::SetInt("MPX_K26_GENERAL_BS", generalBits);
				Stats::SetInt("MPX_K26_GENERAL_BS2", -1);
				Stats::SetInt("MPX_K26_ROBBERY_PROG", robberyProg);
				Stats::SetInt("MPX_K26_SCOPING_BS", scopingBS);
				Stats::SetInt("MPX_K26_POI_BS", poiBS);
				Stats::SetInt("MPX_K26_STOLENLAST_BS", 0);
				Stats::SetInt("MPX_K26_HEIST_TARGET", _KortzCenterPrimaryTarget.GetState());
			}
		};

		static SkipFingerprint _KortzCenterSkipFingerprint{"kortzcenterheistskipfingerprint", "跳过指纹破解", "跳过电脑室的指纹破解小游戏"};
		static SkipSignalNodes _KortzCenterSkipSignalNodes{"kortzcenterheistskipsignalnodes", "跳过信号节点", "跳过金库键盘的信号节点破解"};
		static SkipDataCrack _KortzCenterSkipDataCrack{"kortzcenterheistskipdatacrack", "跳过数据破解", "跳过数据破解小游戏"};
		static CutGlass _KortzCenterCutGlass{"kortzcenterheistcutglass", "切开玻璃", "瞬间切开陈列柜玻璃"};
		static DisableLaserGrid _KortzCenterDisableLaser{"kortzcenterheistdisablelaser", "禁用激光网", "禁用激光安保网"};
		static TakePrimaryTarget _KortzCenterTakePrimary{"kortzcenterheisttakeprimary", "拿取主要目标", "拿取主要目标画作（站在附近）"};
		static TakeSecondaryTarget _KortzCenterTakeSecondary{"kortzcenterheisttakesecondary", "拿取次要目标", "拿取次要战利品（站在附近）"};
		static Setup _KortzCenterSetup{"kortzcenterheistsetup", "准备", "设置 Kortz Center 抢劫任务"};
		static AutoEnterPcAccessCode _KortzCenterAutoEnterPcAccessCode{"kortzcenterheistautoenterpcaccesscode", "自动输入电脑门禁密码", "自动输入电脑门禁密码"};
		static DisableCameras _KortzCenterDisableCameras{"kortzcenterheistdisablecameras", "禁用摄像头", "禁用室内摄像头"};
	}
}
