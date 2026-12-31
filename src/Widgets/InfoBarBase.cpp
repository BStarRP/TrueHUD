#include "Widgets/InfoBarBase.h"
#include "Offsets.h"
#include "Settings.h"
#include "Utils.h"
#include "HUDHandler.h"
#include "NPCNameProvider.h"

namespace
{
	enum class Tier { Novice, Apprentice, Adept, Expert, Master, Legendary };

	Tier CombatTier(uint32_t level)
	{
		if (level <= 8) return Tier::Novice;
		if (level <= 20) return Tier::Apprentice;
		if (level <= 35) return Tier::Adept;
		if (level <= 50) return Tier::Expert;
		if (level <= 80) return Tier::Master;
		return Tier::Legendary;
	}

	constexpr uint32_t tierColors[] = { 0x9D9E9E, 0x7175D6, 0x5DAD60, 0xC5D321, 0xA062C9, 0xE89555 };
	constexpr uint32_t ink = 0x19151B;

	// Local coordinates in the indicator clip. The wide boss bar centers its larger soul gem at x = -22.6.
	struct Point { double x, y; };

	void DrawBadges(RE::GFxValue& clip, Tier tier, unsigned pluses, bool boss, bool bossBar, CreatureType type)
	{
		using Value = RE::GFxValue;
		const auto color = tierColors[static_cast<size_t>(tier)];
		// Pack badges from the native gem out. The tier and its marks stay together.
		double edge = bossBar ? -41 : -14;
		double center = 0;
		double scale = 1;
		const auto slot = [&](double radius, double size) {
			scale = size;
			center = edge - 3 - radius * size;
			edge = center - radius * size;
		};
		const auto point = [&](const char* op, Point p) {
			clip.Invoke(op, std::array<Value, 2>{ center + p.x * scale, p.y * scale });
		};
		const auto shape = [&](uint32_t fill, std::initializer_list<Point> path, double stroke = 1.6) {
			if (stroke > 0) {
				clip.Invoke("lineStyle", std::array<Value, 3>{ stroke * scale, ink, 100 });
			} else {
				clip.Invoke("lineStyle");
			}
			clip.Invoke("beginFill", std::array<Value, 2>{ fill, 100 });
			point("moveTo", *path.begin());
			for (auto it = path.begin() + 1; it != path.end(); ++it) {
				point("lineTo", *it);
			}
			point("lineTo", *path.begin());
			clip.Invoke("endFill");
		};

		if (type != CreatureType::None) {
			slot(12, 1);
			shape(0x24202B, {{-12,0},{-9,-9},{0,-12},{9,-9},{12,0},{9,9},{0,12},{-9,9}});
			switch (type) {
			case CreatureType::Undead:
				shape(0xDEE5D0, {{-6,5},{-6,-4},{-3,-8},{3,-8},{6,-4},{6,5},{8,5},{8,7},{-8,7},{-8,5}}, 0);
				shape(ink, {{-1,-5},{1,-5},{1,-3},{4,-3},{4,-1},{1,-1},{1,4},{-1,4},{-1,-1},{-4,-1},{-4,-3},{-1,-3}}, 0);
				break;
			case CreatureType::Construct:
				shape(0xF6C56D, {{-2,-9},{2,-9},{2,-6},{5,-5},{7,-7},{9,-4},{6,-2},{6,2},{9,4},{7,7},
					{5,5},{2,6},{2,9},{-2,9},{-2,6},{-5,5},{-7,7},{-9,4},{-6,2},{-6,-2},{-9,-4},{-7,-7},{-5,-5},{-2,-6}}, 0);
				shape(ink, {{-3,-2},{0,-4},{3,-2},{3,2},{0,4},{-3,2}}, 0);
				break;
			case CreatureType::Daedra:
				shape(0xFF7751, {{-8,-9},{-3,-5},{0,-6},{3,-5},{8,-9},{6,-3},{8,1},{6,6},{0,10},{-6,6},{-8,1},{-6,-3}}, 0);
				shape(ink, {{0,-4},{3,0},{2,4},{0,7},{-2,4},{-3,0}}, 0);
				break;
			case CreatureType::Pet:
				shape(0x91E6CC, {{-7,5},{-3,0},{0,-1},{3,0},{7,5},{6,8},{3,8},{0,7},{-3,8},{-6,8}}, 0);
				for (int side : {-1, 1}) {
					const double x = 3 * side;
					shape(0x91E6CC, {{x-2,-6},{x,-9},{x+2,-6},{x+2,-4},{x,-3},{x-2,-4}}, 0);
					const double y = 8 * side;
					shape(0x91E6CC, {{y-2,-2},{y,-5},{y+2,-2},{y,1}}, 0);
				}
				break;
			case CreatureType::Summoned:
				// Reduced Conjuration gate from Mereth skillIcons g40 (Game Icons, CC BY 3.0).
				shape(0xD1ABFF, {{-9,-9},{0,-7},{9,-9},{9,-6},{6,-5},{9,8},{5,8},{3,-4},{-3,-4},{-5,8},{-9,8},{-6,-5},{-9,-6}}, 0);
				shape(0xEDE0FF, {{0,-3},{3,2},{0,7},{-3,2}}, 0);
				break;
			default:
				break;
			}
		}

		slot(boss ? 15 : 10, boss ? 1.5 : 1.8);
		if (boss) {
			// Gilded, pointed bezel with a jewel at each pole.
			shape(0xF4CB79, {{0,-17},{6,-12},{14,-13},{12,-6},{15,0},{12,6},{14,13},{6,12},
				{0,17},{-6,12},{-14,13},{-12,6},{-15,0},{-12,-6},{-14,-13},{-6,-12}});
			shape(0x292027, {{0,-12},{9,-10},{12,0},{9,10},{0,12},{-9,10},{-12,0},{-9,-10}}, 1);
			for (double y : {-13.5, 13.5}) {
				shape(0xB43229, {{-2,y},{0,y-2},{2,y},{0,y+2}}, 0.8);
			}
		}

		switch (tier) {
		case Tier::Novice:
			shape(color, {{0,-9},{8,-6},{7,2},{4,7},{0,10},{-4,7},{-7,2},{-8,-6}});
			shape(0x564A3E, {{0,-6},{5,-4},{4,2},{0,7},{-4,2},{-5,-4}}, 0);
			shape(0xE1D7BD, {{-1,-6},{1,-6},{1,5},{0,7},{-1,5}}, 0);
			break;
		case Tier::Apprentice:
		case Tier::Adept:
			// Mirror the second blade for crossed swords.
			for (double s : { -1., 1. }) {
				if (s < 0 && tier == Tier::Apprentice) continue;
				shape(color, {{9*s,-9},{8*s,-4},{-1*s,4},{1*s,6},{-1*s,8},{-4*s,6},
					{-7*s,9},{-9*s,7},{-6*s,4},{-8*s,1},{-6*s,-1},{-4*s,1},{4*s,-8}});
				shape(0xF5F4E9, {{7*s,-7},{-2*s,3},{-3*s,2},{4*s,-6}}, 0);
			}
			break;
		case Tier::Expert:
			for (double s : {-1., 1.}) {
				shape(color, {{2*s,-3},{10*s,-7},{8*s,-2},{5*s,-1},{8*s,0},{3*s,4},{2*s,3}});
			}
			shape(0xF5F4E9, {{0,-10},{2.5,-6},{2,2},{5,2},{5,5},{1.5,5},{1.5,9},
				{-1.5,9},{-1.5,5},{-5,5},{-5,2},{-2,2},{-2.5,-6}});
			break;
		case Tier::Master:
			shape(color, {{-10,-6},{-4,0},{0,-9},{4,0},{10,-6},{7,7},{-7,7}});
			shape(0xF9D889, {{-7,4},{7,4},{7,6},{-7,6}}, 0);
			shape(0xFFF1CA, {{0,-4},{2,0},{0,2},{-2,0}}, 0.8);
			break;
		case Tier::Legendary:
			shape(color, {{-10,-10},{-4,-5},{0,-7},{4,-5},{10,-10},{8,-2},{6,0},{8,3},
				{4,4},{3,9},{-3,9},{-4,4},{-8,3},{-6,0},{-8,-2}});
			for (double s : {-1., 1.}) {
				shape(ink, {{6*s,-3},{4*s,2},{1*s,2},{1*s,0}}, 0);
				shape(ink, {{1*s,4},{2*s,7},{0.5*s,7}}, 0);
			}
			break;
		}

		for (unsigned i = 0; i < pluses; ++i) {
			const double x = -(boss ? 22. : 16.) - 11 * i;
			for (bool outline : { true, false }) {
				clip.Invoke("lineStyle", std::array<Value, 3>{ (outline ? 4 : 2) * scale, outline ? ink : color, 100 });
				point("moveTo", {x - 3.5, 0});
				point("lineTo", {x + 3.5, 0});
				point("moveTo", {x, -3.5});
				point("lineTo", {x, 3.5});
			}
		}
	}
}

namespace Scaleform
{
	void InfoBarBase::UpdateBadges(uint32_t level, bool boss, CreatureType type)
	{
		if (_badgeLevel == level && _badgeBoss == boss && _badgeType == type) {
			return;
		}
		RE::GFxValue indicator, badge;
		if (!_object.GetMember("Indicator", &indicator) || !indicator.IsDisplayObject()) {
			return;
		}
		if (indicator.GetMember("Badges", &badge) && badge.IsDisplayObject()) {
			badge.Invoke("clear");
		} else if (!indicator.CreateEmptyMovieClip(&badge, "Badges")) {
			return;
		}
		const bool wide = _barType == BarType::kBossInfoBar;
		const auto mode = wide ? Settings::uBossBarIndicatorMode : Settings::uInfoBarIndicatorMode;
		const float size = level && mode == InfoBarIndicatorMode::kSoulIcon ? 80.f : 100.f;
		RE::GFxValue::DisplayInfo display;
		display.SetScale(size, size);
		indicator.SetDisplayInfo(display);
		if (level) {
			const unsigned marks = level >= 120 ? 2 : level >= 100 ? 1 : 0;
			DrawBadges(badge, CombatTier(level), marks, boss, wide, type);
		}
		_badgeLevel = level;
		_badgeBoss = boss;
		_badgeType = type;
	}


	void InfoBarBase::Initialize()
	{
		LoadConfig();
		SetWidgetState(WidgetStateMode::kShow);
	}

	void InfoBarBase::Dispose()
	{
		_object.Invoke("cleanUp", nullptr, nullptr, 0);
	}

	void InfoBarBase::SetWidgetState(WidgetStateMode a_state)
	{
		switch (a_state) {
		case WidgetStateMode::kAdd:
			if (_widgetState == kPendingHide || _widgetState == kPendingRemoval || _widgetState == kHidden) {
				_widgetState = kActive;
			}
		case WidgetStateMode::kShow:
			if (_widgetState == kPendingHide || _widgetState == kHidden) {
				_widgetState = kActive;
			}
			break;
		case WidgetStateMode::kHide:
			if (_widgetState == kActive) {
				_widgetState = kPendingHide;
			}
			break;
		case WidgetStateMode::kRemove:
			if (_widgetState < kPendingRemoval) {
				_widgetState = kPendingRemoval;
			}
			break;
		case WidgetStateMode::kTargetKilled:
			if (_widgetState < kDelayedRemoval) {
				_widgetState = kDelayedRemoval;
			}
			break;
		}
	}

	void InfoBarBase::FlashActorValue(RE::ActorValue a_actorValue, bool a_bLong)
	{
		RE::GFxValue args[2];
		args[0].SetNumber(static_cast<int32_t>(a_actorValue));
		args[1].SetBoolean(a_bLong);

		_object.Invoke("flashAV", nullptr, args, 2);
	}

	void InfoBarBase::FlashSpecial(bool a_bLong)
	{
		RE::GFxValue arg;
		arg.SetBoolean(a_bLong);

		_object.Invoke("flashSpecial", nullptr, &arg, 1);
	}

	void InfoBarBase::RefreshColors()
	{
		using ColorType = TRUEHUD_API::BarColorType;

		auto hudMenu = HUDHandler::GetTrueHUDMenu();

		RE::GFxValue args[20];
		args[0].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kHealth, ColorType::BarColor));
		args[1].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kHealth, ColorType::PhantomColor));
		args[2].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kHealth, ColorType::BackgroundColor));
		args[3].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kHealth, ColorType::PenaltyColor));
		args[4].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kHealth, ColorType::FlashColor));
		args[5].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kMagicka, ColorType::BarColor));
		args[6].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kMagicka, ColorType::PhantomColor));
		args[7].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kMagicka, ColorType::BackgroundColor));
		args[8].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kMagicka, ColorType::PenaltyColor));
		args[9].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kMagicka, ColorType::FlashColor));
		args[10].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kStamina, ColorType::BarColor));
		args[11].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kStamina, ColorType::PhantomColor));
		args[12].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kStamina, ColorType::BackgroundColor));
		args[13].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kStamina, ColorType::PenaltyColor));
		args[14].SetNumber(hudMenu->GetBarColor(_refHandle, RE::ActorValue::kStamina, ColorType::FlashColor));
		args[15].SetNumber(hudMenu->GetSpecialBarColor(_refHandle, ColorType::BarColor));
		args[16].SetNumber(hudMenu->GetSpecialBarColor(_refHandle, ColorType::PhantomColor));
		args[17].SetNumber(hudMenu->GetSpecialBarColor(_refHandle, ColorType::BackgroundColor));
		args[18].SetNumber(hudMenu->GetSpecialBarColor(_refHandle, ColorType::PenaltyColor));
		args[19].SetNumber(hudMenu->GetSpecialBarColor(_refHandle, ColorType::FlashColor));
		_object.Invoke("setColors", nullptr, args, 20);
	}

	void InfoBarBase::UpdateInfo()
	{	
		auto playerCharacter = RE::PlayerCharacter::GetSingleton();

		if (!_refHandle || !_refHandle.get()) {
			_widgetState = WidgetState::kRemoved;
			return;
		}

		auto actor = _refHandle.get()->As<RE::Actor>();
		if (!actor) {
			_widgetState = WidgetState::kRemoved;
			return;
		}
		
		auto hudMenu = HUDHandler::GetTrueHUDMenu();

		auto targetHandle = hudMenu->GetTarget();
		auto softTargetHandle = hudMenu->GetSoftTarget();

		bool bIsTeammate = Utils::IsPlayerTeammateOrSummon(actor);

		TargetType targetType;
		if (targetHandle && _refHandle == targetHandle) {
			targetType = kTarget;
		} else if (!targetHandle && _refHandle == softTargetHandle) {
			targetType = kTarget;
		} else if (actor->IsHostileToActor(playerCharacter)) {
			targetType = kEnemy;
		} else if (bIsTeammate) {
			targetType = kTeammate;
		} else {
			targetType = kOther;
		}

		if (targetType == kTarget && _widgetState == kPendingRemoval) {
			SetWidgetState(WidgetStateMode::kAdd);
		}

		TargetState targetState;
		if (actor->IsDead()) {
			targetState = kDead;
		} else if (actor->AsActorState()->IsBleedingOut()) {
			targetState = actor->IsEssential() ? kBleedingOutEssential : kBleedingOut;
		} else {
			targetState = kAlive;
		}

		if (_widgetState < kDelayedRemoval) {
			RE::GFxValue result;
			_object.Invoke("isHidden", &result);
			if (result.GetBool()) {
				_widgetState = WidgetState::kHidden;
			}

			const auto shouldBarBeDisplayed = [&]() {
				if (_barType == BarType::kBossInfoBar) {
					return !bIsTeammate && actor->IsInCombat() && actor->IsHostileToActor(playerCharacter);
				} else if (_barType == BarType::kActorInfoBar) {
					if (targetType > kTarget && !actor->IsInCombat()) {
						return false;
					}
					switch (targetType) {
					case TargetType::kTarget:
						return true;
					case TargetType::kEnemy:
						return Settings::uInfoBarDisplayHostiles > InfoBarsDisplayMode::kNever;
					case TargetType::kTeammate:
						return Settings::uInfoBarDisplayTeammates > InfoBarsDisplayMode::kNever;
					case TargetType::kOther:
						return Settings::uInfoBarDisplayOthers > InfoBarsDisplayMode::kNever;
					}
				}
				return false;
			};

			if (targetState > kBleedingOut) {
				SetWidgetState(WidgetStateMode::kTargetKilled);
			} else if (!shouldBarBeDisplayed()) {
				SetWidgetState(WidgetStateMode::kRemove);
			} else if (_barType == BarType::kActorInfoBar) {
				if (_bIsOffscreen) {
					SetWidgetState(WidgetStateMode::kHide);
				} else {
					bool r8 = false;
					bool bHasLOS = playerCharacter->HasLineOfSight(actor, r8);
					bool bVisible = bHasLOS && !Utils::IsActorConcealed(actor);
					if (bVisible) {
						SetWidgetState(WidgetStateMode::kShow);
					} else {
						SetWidgetState(WidgetStateMode::kHide);
					}
				}
			} 
		}

		auto targetName = NPCNameProvider::GetSingleton()->GetName(actor);
		const auto nativeLevel = actor->GetLevel();
		auto hudHandler = HUDHandler::GetSingleton();
		const auto [targetLevel, namedBoss, serverSoul, type] = hudHandler->GetCombatInfo(_refHandle, nativeLevel);

		uint32_t levelColor = Settings::uDefaultColor;
		uint32_t outlineColor = Settings::uDefaultColorOutline;
		if (bIsTeammate) {
			levelColor = Settings::uTeammateColor;
			outlineColor = Settings::uTeammateColorOutline;
		} else {
			levelColor = tierColors[static_cast<size_t>(CombatTier(targetLevel))];
			if (Settings::bInfoBarLevelColorOutline) {
				outlineColor = levelColor;
			}
		}

		uint32_t soulType = 0;
		
		if (serverSoul >= 0) {
			soulType = serverSoul;
		} else if (Settings::kywd_Dragon && actor->HasKeyword(Settings::kywd_Dragon)) {
			soulType = 7;
		} else if (Settings::kywd_noSoulTrap && actor->HasKeyword(Settings::kywd_noSoulTrap)) {
			soulType = 0;
		} else if (auto isSentient = IsSentient(actor)) {  // If sentient, then don't bother - all sentients have black soul gem levels
			soulType = 6;
		} else {
			soulType = GetSoulType(nativeLevel, static_cast<uint8_t>(isSentient));
		}

		auto actorValueOwner = actor->AsActorValueOwner();
		float permanentHealth = actorValueOwner->GetPermanentActorValue(RE::ActorValue::kHealth);
		float temporaryHealth = actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kHealth);
		float maxHealth = permanentHealth + temporaryHealth;
		float health;
		if (targetState == kDead || targetState == kBleedingOutEssential) {
			health = 0;
		} else {
			health = actorValueOwner->GetActorValue(RE::ActorValue::kHealth);
		}
		float permanentMagicka = actorValueOwner->GetPermanentActorValue(RE::ActorValue::kMagicka);
		float temporaryMagicka = actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMagicka);
		float maxMagicka = permanentMagicka + temporaryMagicka;
		float magicka = actorValueOwner->GetActorValue(RE::ActorValue::kMagicka);
		float permanentStamina = actorValueOwner->GetPermanentActorValue(RE::ActorValue::kStamina);
		float temporaryStamina = actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kStamina);
		float maxStamina = permanentStamina + temporaryStamina;
		float stamina = actorValueOwner->GetActorValue(RE::ActorValue::kStamina);
		
		RE::GFxValue args[18];
		args[0].SetNumber(targetType);
		args[1].SetNumber(_widgetState);
		args[2].SetNumber(_depth);
		args[3].SetNumber(targetState);
		args[4].SetString(targetName);
		args[5].SetNumber(targetLevel);
		args[6].SetNumber(levelColor);
		args[7].SetNumber(outlineColor);
		args[8].SetNumber(soulType);
		args[9].SetNumber(ceil(maxHealth));
		args[10].SetNumber(ceil(health));
		args[11].SetNumber(Utils::GetPct(health, maxHealth));
		args[12].SetNumber(ceil(maxMagicka));
		args[13].SetNumber(ceil(magicka));
		args[14].SetNumber(Utils::GetPct(magicka, maxMagicka));
		args[15].SetNumber(ceil(maxStamina));
		args[16].SetNumber(ceil(stamina));
		args[17].SetNumber(Utils::GetPct(stamina, maxStamina));

		// The SWF refreshes its gem only on a level change, even under a fixed dungeon floor.
		if (serverSoul != _lastSoul) {
			_object.SetMember("targetLevel", -1);
			_lastSoul = serverSoul;
		}
		_object.Invoke("updateData", nullptr, args, 18);
		const bool bossBar = _barType == BarType::kBossInfoBar;
		const bool showIndicator = bossBar ? Settings::bBossBarDisplayIndicator :
			static_cast<uint32_t>(Settings::uInfoBarDisplayIndicator) > targetType;
		if (showIndicator) {
			const bool showBadges = serverSoul >= 0 && (!bIsTeammate || type == CreatureType::Summoned || type == CreatureType::Pet);
			UpdateBadges(showBadges ? targetLevel : 0, showBadges && (bossBar || namedBoss), showBadges ? type : CreatureType::None);
		}

		if (hudHandler && hudHandler->bSpecialFunctionsProvided) {
			RE::GFxValue specialArgs[3];
			auto maxSpecial = fmax(hudHandler->GetMaxSpecial(actor), 0.f);
			auto currentSpecial = fmax(hudHandler->GetCurrentSpecial(actor), 0.f);

			specialArgs[0].SetNumber(ceil(maxSpecial));
			specialArgs[1].SetNumber(ceil(currentSpecial));
			specialArgs[2].SetNumber(Utils::GetPct(currentSpecial, maxSpecial));
			_object.Invoke("updateSpecial", nullptr, specialArgs, 3);
		}
	}
}
