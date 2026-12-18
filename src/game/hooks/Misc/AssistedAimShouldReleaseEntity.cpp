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

	bool Misc::AssistedAimShouldReleaseEntity(__int64 a1)
	{
		auto entity = *(CDynamicEntity**)(a1 + 0x38);

		if (entity && entity->IsPed())
		{
			Ped ped(entity);
			bool is_dead = ped.IsDead();
			bool occluded = !is_dead && _AimbotReleaseOccludedPed.GetState() && ped.IsOccluded();

			if (is_dead || occluded)
			{
				*(CDynamicEntity**)(a1 + 0x38) = nullptr;
				if (!Pointers.AssistedAimFindNewTarget(a1))
				{
					*(CDynamicEntity**)(a1 + 0x38) = entity; // failed, restore original entity to avoid issues
					if (occluded || (is_dead && _AimbotReleaseDeadPed.GetState()))
						return true;
				}
			}
		}

		return BaseHook::Get<Misc::AssistedAimShouldReleaseEntity, DetourHook<decltype(&Misc::AssistedAimShouldReleaseEntity)>>()->Original()(a1);
	}
}