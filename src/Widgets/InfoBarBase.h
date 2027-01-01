#pragma once
#include "TrueHUDAPI.h"

enum class CreatureType : uint8_t { None, Undead, Construct, Daedra, Summoned, Pet, Animal, Humanoid, Creature, Dragon };

enum class ConditionBadge : uint8_t { None, Stagger, Bound, Mind, Silence, Slow };

namespace Scaleform
{
	class InfoBarBase : public TRUEHUD_API::WidgetBase
	{
	public:
		enum TargetType : std::uint8_t
		{
			kTarget = 0,
			kEnemy = 1,
			kTeammate = 2,
			kOther = 3,
		};

		enum TargetState : std::uint8_t
		{
			kAlive = 0,
			kStunned = 1,
			kBleedingOut = 2,
			kBleedingOutEssential = 3,
			kDead = 4
		};

		enum WidgetStateMode : std::uint8_t
		{
			kAdd = 0,
			kShow = 1,
			kHide = 2,
			kRemove = 3,
			kTargetKilled = 4
		};

		enum BarType : std::uint8_t
		{
			kActorInfoBar = 0,
			kBossInfoBar = 1
		};

		InfoBarBase(RE::GPtr<RE::GFxMovieView> a_view, RE::ObjectRefHandle a_refHandle) :
			WidgetBase(a_view, a_refHandle.native_handle()),
			_refHandle(a_refHandle)
		{}

		virtual void Initialize() override;
		virtual void Dispose() override;

		virtual void SetWidgetState(WidgetStateMode a_state);
		virtual void FlashActorValue(RE::ActorValue a_actorValue, bool a_bLong);
		virtual void FlashSpecial(bool a_bLong);
		virtual void RefreshColors();

		RE::ObjectRefHandle _refHandle;

	protected:
		virtual void UpdatePosition() = 0;
		virtual void LoadConfig() = 0;

		virtual void UpdateInfo();

		void UpdateBadges(uint32_t level, bool boss, CreatureType type, bool hasSoul, uint8_t wildlife);
		void UpdateCondition(ConditionBadge condition, double fraction);
		unsigned _ringSteps = 0;
		ConditionBadge _condition = ConditionBadge::None;
		double _conditionWidth = 0;
		bool _badgeHasSoul = false;
		uint8_t _wildlife = 0;
		CreatureType _badgeType = CreatureType::None;
		int _lastSoul = -1;
		uint32_t _badgeLevel = 0;
		bool _badgeBoss = false;
		bool _bIsOffscreen = false;

		BarType _barType;
	};
}
