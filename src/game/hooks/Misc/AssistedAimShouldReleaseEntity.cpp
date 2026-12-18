#include "core/hooking/DetourHook.hpp"
#include "core/commands/BoolCommand.hpp"
#include "game/hooks/Hooks.hpp"
#include "types/entity/CDynamicEntity.hpp"
#include "game/gta/Ped.hpp"
#include "game/pointers/Pointers.hpp"

namespace YimMenu::Hooks
{
	static BoolCommand _AimbotReleaseDeadPed{"aimbotreleasedeadped", "释放死亡目标", "目标死亡后自动解除锁定"};
	static BoolCommand _AimbotReleaseOccludedPed{"aimbotreleaseoccludedped", "释放不可见目标", "目标被墙体或建筑遮挡时自动解除锁定", true};

	static bool _QueryFaultLogged{};

	// the logger statement needs a destructor, which SEH functions cannot host; keep it in a callee that is never inlined
	__attribute__((noinline)) static void LogQueryFault(const char* message)
	{
		LOG(WARNING) << message;
	}

	bool Misc::AssistedAimShouldReleaseEntity(__int64 a1)
	{
		auto entity = *(CDynamicEntity**)(a1 + 0x38);

		if (entity && entity->IsPed())
		{
			bool is_dead{};
			bool occluded{};

			// we are on the game's own aim stack here, so a faulting query must not unwind into its caller
			__try
			{
				Ped ped(entity);
				is_dead = ped.IsDead();
				occluded = !is_dead && _AimbotReleaseOccludedPed.GetState() && ped.IsOccluded();
			}
			__except (EXCEPTION_EXECUTE_HANDLER)
			{
				if (!_QueryFaultLogged)
				{
					_QueryFaultLogged = true;
					LogQueryFault("自瞄释放回调查询实体状态时触发异常，已停用死亡与遮挡自动释放");
				}
				is_dead = false;
				occluded = false;
			}

			if (occluded)
			{
				// releasing only: asking the game to retarget a live ped is a state it never sees on its own
				*(CDynamicEntity**)(a1 + 0x38) = nullptr;
				return true;
			}

			if (is_dead)
			{
				*(CDynamicEntity**)(a1 + 0x38) = nullptr;
				if (!Pointers.AssistedAimFindNewTarget(a1))
				{
					*(CDynamicEntity**)(a1 + 0x38) = entity; // failed, restore original entity to avoid issues
					if (_AimbotReleaseDeadPed.GetState())
						return true;
				}
			}
		}

		return BaseHook::Get<Misc::AssistedAimShouldReleaseEntity, DetourHook<decltype(&Misc::AssistedAimShouldReleaseEntity)>>()->Original()(a1);
	}
}