#include "core/commands/FloatCommand.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/util/Joaat.hpp"
#include "core/util/Math.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/GUI.hpp"
#include "game/gta/Natives.hpp"
#include "game/gta/Pools.hpp"

namespace YimMenu::Features
{
namespace
{
	constexpr int headBone = 37193; // SKEL_Head, the same bone the ESP head circle is drawn on
	constexpr int torsoBone = 23553; // SKEL_Spine3, fallback for peds without a usable head bone
	constexpr float minimumRange = 1.5f;
	constexpr float rayLength = 2000.f;

	// measured from the camera axis, so it stays the crosshair at any resolution, aspect ratio or zoom
	static FloatCommand _ForceHitAimAngle{"forcehitaimangle", "命中夹角", "以准星视线为轴，落在此夹角（度）内且最靠近视线的 NPC 会被补弹", 1.0f, 30.0f, 6.0f};

	bool IsUsableWeapon(Hash weaponHash)
	{
		const auto group = WEAPON::GET_WEAPONTYPE_GROUP(weaponHash);
		return group != "GROUP_MELEE"_J && group != "GROUP_THROWN"_J && group != "GROUP_UNARMED"_J;
	}

	bool IsNonPlayerPed(::Entity entity)
	{
		if (!entity || ENTITY::GET_ENTITY_TYPE(entity) != 1)
			return false;

		// deliberately excludes other players; this feature only ever redirects rounds onto AI peds
		return !PED::IS_PED_A_PLAYER(entity);
	}

	int FindFreeAimPed(::Player player)
	{
		int target{};
		if (PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(player, &target) && IsNonPlayerPed(target))
			return target;

		return 0;
	}

	// the reticle test above only reports a ped once the crosshair is almost exactly on it, so also take whoever sits closest to the line the camera is looking along
	int FindCrosshairPed()
	{
		if (!GetPedPool())
			return 0;

		const rage::fvector3 camera_position = CAMERA::GET_GAMEPLAY_CAM_COORD();
		const auto forward = Math::RotationToDirection(CAMERA::GET_GAMEPLAY_CAM_ROT(0));
		// larger cosine == smaller angle, so the limit doubles as the starting best and the winner is whoever is nearest the axis
		float best_cosine = std::cos(Math::DegToRad(_ForceHitAimAngle.GetState()));
		int best{};

		for (Ped ped : Pools::GetPeds())
		{
			if (!ped || ped.IsPlayer() || ped.IsDead())
				continue;

			const auto chest = ped.GetBonePosition(torsoBone);
			if (std::fabs(chest.x) + std::fabs(chest.y) + std::fabs(chest.z) < 1.f)
				continue; // a ped without that bone answers with the world origin

			const auto to_ped = chest - camera_position;
			const auto length_squared = to_ped.x * to_ped.x + to_ped.y * to_ped.y + to_ped.z * to_ped.z;
			if (length_squared < 1.f)
				continue;

			const float inv_length = 1.f / std::sqrt(length_squared);
			const float cosine = (to_ped.x * forward.x + to_ped.y * forward.y + to_ped.z * forward.z) * inv_length;
			if (cosine <= best_cosine)
				continue;

			best_cosine = cosine;
			best = ped.GetHandle();
		}

		return best;
	}

	int FindRayPed()
	{
		auto camera_direction = Math::RotationToDirection(CAMERA::GET_GAMEPLAY_CAM_ROT(0));
		auto camera_position = CAMERA::GET_GAMEPLAY_CAM_COORD() + camera_direction;
		Vector3 end = camera_position + camera_direction * rayLength;

		const auto probe = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(camera_position.x,
		        camera_position.y,
		        camera_position.z,
		        end.x,
		        end.y,
		        end.z,
		        -1,
		        0,
		        7);

		BOOL did_hit{FALSE};
		Vector3 hit_position{};
		Vector3 surface_normal{};
		int hit_entity{};
		SHAPETEST::GET_SHAPE_TEST_RESULT(probe, &did_hit, &hit_position, &surface_normal, &hit_entity);

		if (!did_hit || !IsNonPlayerPed(hit_entity))
			return 0;

		return hit_entity;
	}

	bool s_InjectedLogged{};
}

	class ForceHit : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		unsigned int m_LastInjectionTime{};

		virtual void OnTick() override
		{
			if (HUD::IS_PAUSE_MENU_ACTIVE() || GUI::IsOpen())
				return;

			auto ped = Self::GetPed();
			if (!ped || ped.IsDead())
				return;

			const auto weapon_hash = ped.GetCurrentWeapon();
			if (!weapon_hash || !IsUsableWeapon(weapon_hash))
				return;

			if (!PED::IS_PED_SHOOTING(ped.GetHandle()))
				return;

			// injecting one round per weapon cycle keeps the extra damage proportional to the real fire rate
			const auto fire_delay = WEAPON::GET_WEAPON_TIME_BETWEEN_SHOTS(weapon_hash) * 1000.f;
			const auto cadence = static_cast<unsigned int>(fire_delay < 50.f ? 50.f : fire_delay);
			const auto now = static_cast<unsigned int>(MISC::GET_GAME_TIMER());
			if (now - m_LastInjectionTime < cadence)
				return;

			const auto target = [&] {
				if (auto free_aim = FindFreeAimPed(Self::GetPlayer().GetId()))
					return free_aim;
				if (auto crosshair = FindCrosshairPed())
					return crosshair;
				return FindRayPed();
			}();
			if (!target || ENTITY::IS_ENTITY_OCCLUDED(target))
				return;

			// peds without that bone answer with the world origin, so sanity check it against the spine instead of trusting the result
			const auto head_position = PED::GET_PED_BONE_COORDS(target, headBone, 0.f, 0.f, 0.f);
			const auto torso_position = PED::GET_PED_BONE_COORDS(target, torsoBone, 0.f, 0.f, 0.f);
			const bool aimed_at_head = MISC::GET_DISTANCE_BETWEEN_COORDS(head_position.x, head_position.y, head_position.z,
			                                   torso_position.x, torso_position.y, torso_position.z, true) < 1.5f;
			const auto target_position = aimed_at_head ? head_position : torso_position;

			const auto distance = MISC::GET_DISTANCE_BETWEEN_COORDS(target_position.x, target_position.y, target_position.z,
			        ped.GetPosition().x, ped.GetPosition().y, ped.GetPosition().z, true);
			if (distance < minimumRange)
				return;

			const auto weapon_entity = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(ped.GetHandle(), 0);
			if (!weapon_entity)
				return;

			Vector3 dim_min;
			Vector3 dim_max;
			MISC::GET_MODEL_DIMENSIONS(ENTITY::GET_ENTITY_MODEL(weapon_entity), &dim_min, &dim_max);
			const auto dimensions = (dim_max - dim_min) * 0.5f;
			const auto muzzle = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(weapon_entity, dimensions.x, 0, dimensions.z * 0.3f);

			m_LastInjectionTime = now;

			MISC::SHOOT_SINGLE_BULLET_BETWEEN_COORDS_IGNORE_ENTITY(muzzle.x,
			        muzzle.y,
			        muzzle.z,
			        target_position.x,
			        target_position.y,
			        target_position.z,
			        static_cast<int>(WEAPON::GET_WEAPON_DAMAGE(weapon_hash, 0)),
			        true,
			        weapon_hash,
			        ped.GetHandle(),
			        true,
			        false,
			        -1.0,
			        weapon_entity,
			        0);

			if (!s_InjectedLogged)
			{
				s_InjectedLogged = true;
				LOGF(INFO, "强制命中已生效：武器 0x{:08X}，距离 {:.0f}m，命中点 {}", weapon_hash, distance, aimed_at_head ? "头部" : "躯干");
			}
		}
	};

	static ForceHit _ForceHit{"forcehit", "强制命中", "开火时向准星视线最近的 NPC 头部补一发"};
}
