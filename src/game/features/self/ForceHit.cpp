#include "core/commands/LoopedCommand.hpp"
#include "core/util/Joaat.hpp"
#include "core/util/Math.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/GUI.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
namespace
{
	constexpr int torsoBone = 23553; // SKEL_Spine3, roughly the center of mass for aiming
	constexpr float minimumRange = 1.5f;
	constexpr float rayLength = 2000.f;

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

	int FindCrosshairPed(::Player player)
	{
		int target{};
		if (PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(player, &target) && IsNonPlayerPed(target) && !ENTITY::IS_ENTITY_OCCLUDED(target))
			return target;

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

		if (!did_hit || !IsNonPlayerPed(hit_entity) || ENTITY::IS_ENTITY_OCCLUDED(hit_entity))
			return 0;

		return hit_entity;
	}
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

			const auto target = FindCrosshairPed(Self::GetPlayer().GetId());
			if (!target)
				return;

			const auto target_position = PED::GET_PED_BONE_COORDS(target, torsoBone, 0.f, 0.f, 0.f);
			if (MISC::GET_DISTANCE_BETWEEN_COORDS(target_position.x, target_position.y, target_position.z,
			        ped.GetPosition().x, ped.GetPosition().y, ped.GetPosition().z, true) < minimumRange)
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
		}
	};

	static ForceHit _ForceHit{"forcehit", "强制命中", "准星指向 NPC 时开火必定命中"};
}
