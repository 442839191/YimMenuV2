#include "game/hooks/Hooks.hpp"
#include "core/util/Joaat.hpp"
#include "types/rage/gameSkeleton.hpp"

namespace YimMenu::Hooks
{
	void Anticheat::GameSkeletonUpdate(rage::gameSkeleton* skeleton, int type)
	{
		// Run() can retire the node it was called on, so every link has to be read before it runs
		for (auto mode = skeleton->m_UpdateModes; mode;)
		{
			auto next_mode = mode->m_Next;

			if (mode->m_Type == type)
			{
				for (auto group = mode->m_Head; group;)
				{
					auto next_group = group->m_Next;

					if (group->m_Hash != "Common Main"_J)
					{
						group->Run();
					}
					else
					{
						for (auto item = static_cast<rage::gameSkeletonUpdateGroup*>(group)->m_Head; item;)
						{
							auto next_item = item->m_Next;

							if (item->m_Hash != 0xA0F39FB6 && item->m_Hash != "TamperActions"_J)
							{
								item->Run();
							}

							item = next_item;
						}
					}

					group = next_group;
				}

				break;
			}

			mode = next_mode;
		}
	}
}