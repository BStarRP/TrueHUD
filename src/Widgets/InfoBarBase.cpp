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

	constexpr uint32_t tierColors[] = { 0x9D9E9E, 0x7175D6, 0x5DAD60, 0xC5D321, 0xA062C9, 0xE89555,
		0xF97832, 0xFF5324, 0xFF3030 };
	constexpr unsigned LegendaryMarks(uint32_t level)
	{
		return level >= 140 ? 3 : level >= 120 ? 2 : level >= 100 ? 1 : 0;
	}

	constexpr uint32_t ink = 0x19151B;

	// Local coordinates in the indicator clip. The wide boss bar centers its larger soul gem at x = -22.6.
	struct Point { double x, y; };

	constexpr double rowX = 19;
	constexpr double rowY = 25;
	constexpr double rowStep = 18;

	void DrawBadges(RE::GFxValue& clip, Tier tier, unsigned pluses, bool boss, double tierX, CreatureType type, uint8_t wildlife)
	{
		using Value = RE::GFxValue;
		const auto color = tierColors[static_cast<size_t>(tier) + pluses];
		double center = rowX + rowStep;
		double yOffset = rowY;
		double scale = 0.61;
		const auto point = [&](const char* op, Point p) {
			clip.Invoke(op, std::array<Value, 2>{ center + p.x * scale, yOffset + p.y * scale });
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

		const auto disc = [&]() {
			shape(0x24202B, {{-12,0},{-9,-9},{0,-12},{9,-9},{12,0},{9,9},{0,12},{-9,9}});
		};
		if (type != CreatureType::None) {
			disc();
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
			case CreatureType::Humanoid:
				shape(0xACDAFA, {{-4,-5},{-2,-8},{2,-8},{4,-5},{4,-2},{2,1},{8,4},{8,7},{-8,7},{-8,4},{-2,1},{-4,-2}}, 0);
				break;
			case CreatureType::Creature:
				shape(0xF1BE90, {{-9,-8},{-3,-4},{3,-4},{9,-8},{7,1},{3,8},{-3,8},{-7,1}}, 0);
				for (int side : {-1, 1}) {
					shape(0x24202B, {{5.*side,-1},{1.*side,1},{2.*side,4},{5.*side,2}}, 0);
				}
				break;
			case CreatureType::Dragon:
				shape(0xFD9574, {{-10,-7},{-3,-4},{0,-9},{3,-4},{10,-7},{6,5},{4,0},{1,3},{0,9},{-1,3},{-4,0},{-6,5}}, 0);
				break;
			case CreatureType::Animal:
			case CreatureType::Pet: {
				const auto paw = type == CreatureType::Pet ? 0x91E6CC : 0xFFD49A;
				shape(paw, {{-7,5},{-3,0},{0,-1},{3,0},{7,5},{6,8},{3,8},{0,7},{-3,8},{-6,8}}, 0);
				for (int side : {-1, 1}) {
					const double x = 3 * side;
					shape(paw, {{x-2,-6},{x,-9},{x+2,-6},{x+2,-4},{x,-3},{x-2,-4}}, 0);
					const double y = 8 * side;
					shape(paw, {{y-2,-2},{y,-5},{y+2,-2},{y,1}}, 0);
				}
				break;
			}
			case CreatureType::Summoned:
				// Reduced Conjuration gate from Mereth skillIcons g40 (Game Icons, CC BY 3.0).
				shape(0xD1ABFF, {{-9,-9},{0,-7},{9,-9},{9,-6},{6,-5},{9,8},{5,8},{3,-4},{-3,-4},{-5,8},{-9,8},{-6,-5},{-9,-6}}, 0);
				shape(0xEDE0FF, {{0,-3},{3,2},{0,7},{-3,2}}, 0);
				break;
			default:
				break;
			}
			center += rowStep;
		}
		if (wildlife & 1) {
			disc();
			shape(0xFFB55E, {{-8,5},{-1,-2},{-5,-4},{8,-8},{5,5},{2,1},{-5,8}}, 0);
			center += rowStep;
		}
		if (wildlife & 2) {
			disc();
			shape(0x7EE9AF, {{0,8},{-8,0},{-8,-5},{-5,-7},{-2,-7},{0,-4},{2,-7},{5,-7},{8,-5},{8,0}}, 0);
		}

		center = tierX;
		yOffset = 0;
		scale = 1.;
		if (boss) {
			shape(0xEFC474, {{0,-17},{5,-13},{13,-13},{13,-5},{17,0},{13,5},{13,13},{5,13},
				{0,17},{-5,13},{-13,13},{-13,5},{-17,0},{-13,-5},{-13,-13},{-5,-13}}, 0.8);
			shape(ink, {{-11,-11},{11,-11},{11,11},{-11,11}}, 0);
			for (double y : {-13., 13.}) {
				shape(0xBC3031, {{-2,y},{0,y-2},{2,y},{0,y+2}}, 0.55);
			}
		} else {
			shape(color, {{-12.7,-12.7},{12.7,-12.7},{12.7,12.7},{-12.7,12.7}}, 0.7);
			shape(ink, {{-11.3,-11.3},{11.3,-11.3},{11.3,11.3},{-11.3,11.3}}, 0);
		}
		scale = 0.9;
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
			if (pluses) {
				constexpr uint32_t gold = 0xFFDA80;
				const bool crowned = pluses == 3;
				scale = 0.68;
				yOffset = 1.5;
				for (double s : {-1., 1.}) {
					if (pluses >= 2) {
						shape(color, {{5*s,-2},{15*s,-8},{13*s,-2},{10*s,0},{13*s,0},{10*s,4},{6*s,5},{5*s,2}}, 1.25);
						shape(crowned ? gold : 0xFFBE74, {{8*s,-1},{13*s,-5},{12*s,-2},{8*s,0}}, 0);
					}
					shape(crowned ? gold : color, {{2*s,-4},{6*s,-6},{9*s,-9},{10*s,-13},{11*s,-8},{10*s,-5},{7*s,-1},{4*s,1}}, 1.25);
					shape(0xFFF0CE, {{7*s,-5},{10.6*s,-10},{9*s,-5}}, 0);
				}
				shape(color, {{-8,-7},{-3,-5},{0,-7},{3,-5},{8,-7},{7,-1},{5,1},{7,3},{4,4},{2.5,8},
					{-2.5,8},{-4,4},{-7,3},{-5,1},{-7,-1}}, 1.25);
				if (crowned) {
					shape(gold, {{-6.5,-11},{-2.6,-8.7},{0,-15},{2.6,-8.7},{6.5,-11},{4.2,-5},{-4.2,-5}}, 1.25);
					shape(0x873734, {{0,-11},{1.6,-8},{0,-6.6},{-1.6,-8}}, 0);
				} else {
					shape(gold, {{0,-10},{2.4,-6},{0,-3},{-2.4,-6}}, 1.25);
				}
			} else {
				shape(color, {{-10,-10},{-4,-5},{0,-7},{4,-5},{10,-10},{8,-2},{6,0},{8,3},
					{4,4},{3,9},{-3,9},{-4,4},{-8,3},{-6,0},{-8,-2}});
			}
			for (double s : {-1., 1.}) {
				shape(ink, {{6*s,-3},{4*s,2},{1*s,2},{1*s,0}}, 0);
				shape(ink, {{1*s,4},{2*s,7},{0.5*s,7}}, 0);
				if (pluses) shape(0xFFF1BE, {{4.6*s,-0.9},{3.6*s,0.8},{2*s,0.8}}, 0);
			}
			break;
		}

		scale = 0.9;
		yOffset = 0;
		for (unsigned i = 0; i < pluses; ++i) {
			const double x = -(boss ? 26. : 21.) - 11 * i;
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
	void InfoBarBase::UpdateCondition(ConditionBadge condition, double fraction)
	{
		using Value = RE::GFxValue;
		if (condition == ConditionBadge::None && _condition == condition) return;
		constexpr unsigned segments = 40;
		constexpr double radius = 11.;
		constexpr double iconScale = 0.9;
		const auto steps = static_cast<unsigned>(std::ceil(fraction * segments));
		Value width, clip;
		if (!_object.GetMember("fCurrentWidth", &width) || !width.IsNumber()) return;
		const double w = width.GetNumber();
		const bool redraw = _condition != condition || _conditionWidth != w;
		if (!redraw && _ringSteps == steps) return;
		if (!_object.GetMember("ConditionBadge", &clip) || !clip.IsDisplayObject()) {
			if (!_object.CreateEmptyMovieClip(&clip, "ConditionBadge")) return;
		}
		Value rim;
		if (!clip.GetMember("Timer", &rim) || !rim.IsDisplayObject()) {
			if (!clip.CreateEmptyMovieClip(&rim, "Timer")) return;
		}
		_condition = condition;
		_conditionWidth = w;
		_ringSteps = steps;
		if (redraw) clip.Invoke("clear");
		rim.Invoke("clear");
		if (condition == ConditionBadge::None) return;

		constexpr uint32_t colors[] = { 0, 0xFFCB57, 0x75DCFF, 0xD49AFF, 0xFF8278, 0x8CCEC3 };
		const auto color = colors[static_cast<size_t>(condition)];
		const double center = w / 2 + (_barType == BarType::kBossInfoBar ? 22.6 : 16.);
		// Start at twelve o'clock. Only the remaining arc changes between steps.
		static const auto circle = [] {
			std::array<Point, segments + 1> points{};
			for (unsigned i = 0; i <= segments; ++i) {
				const double a = 6.283185307179586 * i / segments;
				points[i] = { -radius * std::sin(a), -radius * std::cos(a) };
			}
			return points;
		}();
		const auto arc = [&](Value& layer, uint32_t stroke, unsigned count) {
			layer.Invoke("lineStyle", std::array<Value, 3>{ 1.8, stroke, 100 });
			for (unsigned i = 0; i <= count; ++i) {
				layer.Invoke(i ? "lineTo" : "moveTo", std::array<Value, 2>{ center + circle[i].x, circle[i].y });
			}
		};
		arc(rim, color, steps);
		if (!redraw) return;
		clip.Invoke("beginFill", std::array<Value, 2>{ ink, 100 });
		arc(clip, 0x51483D, segments);
		clip.Invoke("endFill");
		clip.Invoke("lineStyle");
		const auto shape = [&](uint32_t fill, std::initializer_list<Point> path) {
			clip.Invoke("beginFill", std::array<Value, 2>{ fill, 100 });
			bool first = true;
			for (const auto& p : path) {
				clip.Invoke(first ? "moveTo" : "lineTo", std::array<Value, 2>{ center + p.x * iconScale, p.y * iconScale });
				first = false;
			}
			clip.Invoke("lineTo", std::array<Value, 2>{ center + path.begin()->x * iconScale, path.begin()->y * iconScale });
			clip.Invoke("endFill");
		};
		switch (condition) {
		case ConditionBadge::Stagger:
			shape(color, {{-9,-6},{-4,-7},{0,-10},{-4,1},{0,1},{-2,9},{-7,4},{-9,-1}});
			shape(color, {{3,-8},{6,-6},{9,-6},{9,-1},{7,4},{0,10},{5,-2},{0,-2}});
			break;
		case ConditionBadge::Bound:
			shape(color, {{-6,-2},{-6,-6},{0,-10},{6,-6},{6,-2},{4,-2},{4,-5},{0,-7},{-4,-5},{-4,-2}});
			shape(color, {{-8,-3},{0,-2},{8,-3},{7,5},{0,10},{-7,5}});
			shape(ink, {{-2,2},{0,-1},{2,2},{1,3},{2,6},{-2,6},{-1,3}});
			break;
		case ConditionBadge::Mind:
			shape(color, {{-11,0},{-5,-5},{-2,-6},{0,-10},{2,-6},{5,-5},{11,0},{5,5},{2,6},{0,10},{-2,6},{-5,5}});
			shape(ink, {{-8,0},{-3,-4},{3,-4},{8,0},{3,4},{-3,4}});
			shape(color, {{-3,0},{0,-4},{3,0},{0,4}});
			break;
		case ConditionBadge::Silence:
			shape(color, {{-10,0},{-3,-5},{0,-4},{3,-5},{10,0},{4,5},{-4,5}});
			shape(ink, {{-8,0},{-2,-2},{2,-2},{8,0},{2,2},{-2,2}});
			shape(ink, {{-8,6},{6,-9},{9,-6},{-6,9}});
			shape(color, {{-7,8},{-6,4},{7,-8},{6,-4}});
			break;
		case ConditionBadge::Slow:
			shape(color, {{-7,-8},{7,-8},{4,-5},{1,0},{4,5},{7,8},{-7,8},{-4,5},{-1,0},{-4,-5}});
			shape(ink, {{-3,-6},{3,-6},{0,-1}});
			shape(ink, {{-3,6},{0,3},{3,6}});
			break;
		default:
			break;
		}
	}

	void InfoBarBase::UpdateBadges(uint32_t level, bool boss, CreatureType type, bool hasSoul, uint8_t wildlife)
	{
		if (_badgeLevel == level && _badgeBoss == boss && _badgeType == type && _badgeHasSoul == hasSoul && _wildlife == wildlife) {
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
		// The two SWFs use different registration points for the native gem.
		const double anchor = wide ? -22.6 : 0.;
		const bool soulMode = mode == InfoBarIndicatorMode::kSoulIcon;
		if (soulMode) {
			const double factor = level ? (wide ? 0.46 : 0.6) : 1.;
			const double x = level ? (wide ? 15. : 15.5) : anchor;
			const double y = level ? 14. : 0.;
			const auto place = [&](const char* name, double localX, double size) {
				RE::GFxValue part;
				if (indicator.GetMember(name, &part) && part.IsDisplayObject()) {
					RE::GFxValue::DisplayInfo display;
					display.SetPosition(x - localX * factor, y);
					display.SetScale(size * factor, size * factor);
					display.SetAlpha(level && !hasSoul ? 0 : 100);
					part.SetDisplayInfo(display);
				}
			};
			place("Frame", anchor, 100.);
			place("SoulIcon", 0., wide ? 66. : 50.);
		}
		if (level) {
			const auto marks = LegendaryMarks(level);
			const double tierX = soulMode ? (wide ? anchor : -5.5) : anchor - (wide ? 38 : 32);
			DrawBadges(badge, CombatTier(level), marks, boss, tierX, type, wildlife);
		}
		_wildlife = wildlife;
		_badgeHasSoul = hasSoul;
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

		const auto nativeLevel = actor->GetLevel();
		auto hudHandler = HUDHandler::GetSingleton();
		const auto [targetLevel, namedBoss, serverSoul, type, wildlife, badge, expires, durationMs] =
			hudHandler->GetCombatInfo(_refHandle, nativeLevel);
		const double fraction = badge != ConditionBadge::None && durationMs ?
			std::clamp(std::chrono::duration<double, std::milli>(expires - std::chrono::steady_clock::now()).count() / durationMs, 0., 1.) : 0.;
		const auto condition = fraction > 0 ? badge : ConditionBadge::None;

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
					if (targetType > kTarget && condition == ConditionBadge::None && !actor->IsInCombat()) {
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
		uint32_t levelColor = Settings::uDefaultColor;
		uint32_t outlineColor = Settings::uDefaultColorOutline;
		if (bIsTeammate) {
			levelColor = Settings::uTeammateColor;
			outlineColor = Settings::uTeammateColorOutline;
		} else {
			levelColor = tierColors[static_cast<size_t>(CombatTier(targetLevel)) + LegendaryMarks(targetLevel)];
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
		UpdateCondition(targetState == kDead ? ConditionBadge::None : condition, fraction);
		const bool bossBar = _barType == BarType::kBossInfoBar;
		const bool showIndicator = bossBar ? Settings::bBossBarDisplayIndicator :
			static_cast<uint32_t>(Settings::uInfoBarDisplayIndicator) > targetType;
		if (showIndicator) {
			const bool showBadges = serverSoul >= 0 && (!bIsTeammate || type == CreatureType::Summoned || type == CreatureType::Pet);
			UpdateBadges(showBadges ? targetLevel : 0, showBadges && (bossBar || namedBoss), showBadges ? type : CreatureType::None, soulType != 0, showBadges ? wildlife : 0);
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
