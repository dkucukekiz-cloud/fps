// Hero progression. See NPProgression.h.

#include "Sim/NPProgression.h"

#include <algorithm>

namespace NPProgressionPrivate
{
	FNPSkillDef Skill(int32 Id, ENPSkillBranch Branch, const char* Code, const char* Name, const char* Description, int32 Tier, int32 Cost, int32 PrerequisiteId)
	{
		FNPSkillDef Def;
		Def.Id = Id;
		Def.Branch = Branch;
		Def.Code = Code;
		Def.Name = Name;
		Def.Description = Description;
		Def.Tier = Tier;
		Def.Cost = Cost;
		Def.PrerequisiteId = PrerequisiteId;
		return Def;
	}

	std::vector<FNPSkillDef> BuildSkillCatalog()
	{
		std::vector<FNPSkillDef> Skills;
		Skills.reserve(24);

		// Health
		Skills.push_back(Skill(101, ENPSkillBranch::Health, "Health_I", "Dayanıklılık I", "+20 azami sağlık", 1, 1, 0));
		Skills.push_back(Skill(102, ENPSkillBranch::Health, "Health_II", "Dayanıklılık II", "+30 azami sağlık", 2, 2, 101));
		Skills.push_back(Skill(103, ENPSkillBranch::Health, "Regen", "Yenilenme", "Saniyede 1.5 sağlık yenilenir", 2, 2, 101));
		Skills.push_back(Skill(104, ENPSkillBranch::Health, "Health_III", "Dayanıklılık III", "+50 azami sağlık", 3, 3, 102));
		// Web
		Skills.push_back(Skill(201, ENPSkillBranch::Web, "WebRange", "Uzun Ağ", "+%15 ağ menzili", 1, 1, 0));
		Skills.push_back(Skill(202, ENPSkillBranch::Web, "WebSpeed", "Hızlı Ağ", "+%8 sallanma hızı", 2, 2, 201));
		Skills.push_back(Skill(203, ENPSkillBranch::Web, "WebMaster", "Ağ Ustası", "+%10 sallanma hızı", 3, 3, 202));
		// Traversal
		Skills.push_back(Skill(301, ENPSkillBranch::Traversal, "Zip", "Sıçrayış", "Ağ çekme bekleme süresi %20 kısalır", 1, 1, 0));
		Skills.push_back(Skill(302, ENPSkillBranch::Traversal, "Momentum", "İvme", "+%8 sallanma hızı", 2, 2, 301));
		Skills.push_back(Skill(303, ENPSkillBranch::Traversal, "AirTricks", "Hava Akrobasisi", "Hava hareketleri %25 daha fazla XP verir", 2, 2, 301));
		Skills.push_back(Skill(304, ENPSkillBranch::Traversal, "Slingshot", "Süper İtiş", "+%8 sallanma hızı", 3, 3, 302));
		// Combat
		Skills.push_back(Skill(401, ENPSkillBranch::Combat, "Combo_I", "Keskin Yumruk I", "+%10 kombo hasarı", 1, 1, 0));
		Skills.push_back(Skill(402, ENPSkillBranch::Combat, "Combo_II", "Keskin Yumruk II", "+%10 kombo hasarı", 2, 2, 401));
		Skills.push_back(Skill(403, ENPSkillBranch::Combat, "Stealth", "Sessiz Adım", "Fark edilmemiş düşmana %50 fazla hasar", 2, 2, 401));
		Skills.push_back(Skill(404, ENPSkillBranch::Combat, "Finisher", "Yıkıcı Bitiş", "+%25 bitirici hasarı", 3, 3, 402));
		// Focus
		Skills.push_back(Skill(501, ENPSkillBranch::Focus, "Focus_I", "Odak I", "+25 azami odak", 1, 1, 0));
		Skills.push_back(Skill(502, ENPSkillBranch::Focus, "FocusGain", "Odaklanma", "+%20 odak kazanımı", 2, 2, 501));
		Skills.push_back(Skill(503, ENPSkillBranch::Focus, "PerfectDodge", "Kusursuz Kaçınma", "Kusursuz kaçınmada +15 odak", 2, 2, 501));
		Skills.push_back(Skill(504, ENPSkillBranch::Focus, "Focus_II", "Odak II", "+25 azami odak", 3, 3, 502));
		// Special
		Skills.push_back(Skill(601, ENPSkillBranch::Special, "Sense_I", "Örümcek Hissi I", "+%15 kusursuz kaçınma penceresi", 1, 1, 0));
		Skills.push_back(Skill(602, ENPSkillBranch::Special, "Armor", "Çelik Deri", "%10 hasar azaltma", 2, 2, 601));
		Skills.push_back(Skill(603, ENPSkillBranch::Special, "Sense_II", "Örümcek Hissi II", "+%15 kusursuz kaçınma penceresi", 3, 3, 601));
		Skills.push_back(Skill(604, ENPSkillBranch::Special, "Unbreakable", "Kırılmaz", "%10 hasar azaltma", 3, 3, 602));

		return Skills;
	}

	std::vector<FNPCostumeDef> BuildCostumeCatalog()
	{
		std::vector<FNPCostumeDef> Costumes;
		Costumes.push_back({ 1, "Classic", "Klasik", ENPCostumeUnlock::Default, 0 });
		Costumes.push_back({ 2, "Night", "Gece", ENPCostumeUnlock::MissionsCompleted, 8 });
		Costumes.push_back({ 3, "Tech", "Teknolojik", ENPCostumeUnlock::Collectibles, 25 });
		Costumes.push_back({ 4, "Armor", "Zırhlı", ENPCostumeUnlock::HeroLevel, 20 });
		Costumes.push_back({ 5, "Original", "Özgün", ENPCostumeUnlock::SkillsUnlocked, 15 });
		Costumes.push_back({ 6, "Vigilante", "Nöbetçi", ENPCostumeUnlock::MissionsCompleted, 31 });
		return Costumes;
	}
}

FNPHeroProgression::FNPHeroProgression()
{
	Reset();
}

void FNPHeroProgression::Reset()
{
	Level = 1;
	XP = 0;
	SkillPoints = 0;
	UnlockedSkillIds.clear();
	UnlockedCostumeIds.clear();
	UnlockedCostumeIds.push_back(1);
	EquippedCostumeId = 1;
	Collectibles = 0;
}

int32 FNPHeroProgression::GetXPRequiredForLevel(int32 Level)
{
	const int32 Clamped = FMath::Clamp(Level, 1, GetMaxLevel());
	const int32 Step = Clamped - 1;
	return 150 + 60 * Step + 4 * Step * Step;
}

int32 FNPHeroProgression::GetTotalXPForLevel(int32 Level)
{
	int32 Total = 0;
	for (int32 Current = 1; Current < FMath::Clamp(Level, 1, GetMaxLevel()); ++Current)
	{
		Total += GetXPRequiredForLevel(Current);
	}
	return Total;
}

const std::vector<FNPSkillDef>& FNPHeroProgression::GetSkillCatalog()
{
	static const std::vector<FNPSkillDef> Skills = NPProgressionPrivate::BuildSkillCatalog();
	return Skills;
}

const FNPSkillDef* FNPHeroProgression::FindSkill(int32 SkillId)
{
	for (const FNPSkillDef& Skill : GetSkillCatalog())
	{
		if (Skill.Id == SkillId)
		{
			return &Skill;
		}
	}
	return nullptr;
}

const std::vector<FNPCostumeDef>& FNPHeroProgression::GetCostumeCatalog()
{
	static const std::vector<FNPCostumeDef> Costumes = NPProgressionPrivate::BuildCostumeCatalog();
	return Costumes;
}

const FNPCostumeDef* FNPHeroProgression::FindCostume(int32 CostumeId)
{
	for (const FNPCostumeDef& Costume : GetCostumeCatalog())
	{
		if (Costume.Id == CostumeId)
		{
			return &Costume;
		}
	}
	return nullptr;
}

int32 FNPHeroProgression::GetTotalSkillCost()
{
	int32 Total = 0;
	for (const FNPSkillDef& Skill : GetSkillCatalog())
	{
		Total += Skill.Cost;
	}
	return Total;
}

int32 FNPHeroProgression::AddXP(int32 Amount)
{
	if (Amount <= 0 || Level >= GetMaxLevel())
	{
		return 0;
	}
	XP += Amount;
	int32 LevelsGained = 0;
	while (Level < GetMaxLevel() && XP >= GetXPRequiredForLevel(Level))
	{
		XP -= GetXPRequiredForLevel(Level);
		++Level;
		++SkillPoints;
		++LevelsGained;
	}
	if (Level >= GetMaxLevel())
	{
		XP = 0;
	}
	return LevelsGained;
}

int32 FNPHeroProgression::GetXPToNextLevel() const
{
	return (Level >= GetMaxLevel()) ? 0 : GetXPRequiredForLevel(Level) - XP;
}

bool FNPHeroProgression::IsSkillUnlocked(int32 SkillId) const
{
	return std::find(UnlockedSkillIds.begin(), UnlockedSkillIds.end(), SkillId) != UnlockedSkillIds.end();
}

bool FNPHeroProgression::CanUnlockSkill(int32 SkillId) const
{
	const FNPSkillDef* Skill = FindSkill(SkillId);
	if (Skill == nullptr || IsSkillUnlocked(SkillId))
	{
		return false;
	}
	if (SkillPoints < Skill->Cost)
	{
		return false;
	}
	return Skill->PrerequisiteId == 0 || IsSkillUnlocked(Skill->PrerequisiteId);
}

bool FNPHeroProgression::UnlockSkill(int32 SkillId)
{
	if (!CanUnlockSkill(SkillId))
	{
		return false;
	}
	const FNPSkillDef* Skill = FindSkill(SkillId);
	SkillPoints -= Skill->Cost;
	UnlockedSkillIds.push_back(SkillId);
	std::sort(UnlockedSkillIds.begin(), UnlockedSkillIds.end());
	return true;
}

int32 FNPHeroProgression::GetUnlockedSkillCount() const
{
	return static_cast<int32>(UnlockedSkillIds.size());
}

void FNPHeroProgression::GrantSkillPoints(int32 Amount)
{
	if (Amount > 0)
	{
		SkillPoints += Amount;
	}
}

void FNPHeroProgression::AddCollectibles(int32 Amount)
{
	if (Amount > 0)
	{
		Collectibles += Amount;
	}
}

bool FNPHeroProgression::IsCostumeUnlocked(int32 CostumeId) const
{
	return std::find(UnlockedCostumeIds.begin(), UnlockedCostumeIds.end(), CostumeId) != UnlockedCostumeIds.end();
}

bool FNPHeroProgression::CanUnlockCostume(int32 CostumeId, int32 CompletedMissions) const
{
	const FNPCostumeDef* Costume = FindCostume(CostumeId);
	if (Costume == nullptr || IsCostumeUnlocked(CostumeId))
	{
		return false;
	}
	switch (Costume->Unlock)
	{
	case ENPCostumeUnlock::Default:
		return true;
	case ENPCostumeUnlock::MissionsCompleted:
		return CompletedMissions >= Costume->UnlockValue;
	case ENPCostumeUnlock::Collectibles:
		return Collectibles >= Costume->UnlockValue;
	case ENPCostumeUnlock::HeroLevel:
		return Level >= Costume->UnlockValue;
	case ENPCostumeUnlock::SkillsUnlocked:
		return GetUnlockedSkillCount() >= Costume->UnlockValue;
	default:
		return false;
	}
}

bool FNPHeroProgression::UnlockCostume(int32 CostumeId, int32 CompletedMissions)
{
	if (!CanUnlockCostume(CostumeId, CompletedMissions))
	{
		return false;
	}
	UnlockedCostumeIds.push_back(CostumeId);
	std::sort(UnlockedCostumeIds.begin(), UnlockedCostumeIds.end());
	return true;
}

bool FNPHeroProgression::EquipCostume(int32 CostumeId)
{
	if (!IsCostumeUnlocked(CostumeId))
	{
		return false;
	}
	EquippedCostumeId = CostumeId;
	return true;
}

FNPHeroStats FNPHeroProgression::ComputeStats() const
{
	FNPHeroStats Stats;
	for (int32 SkillId : UnlockedSkillIds)
	{
		switch (SkillId)
		{
		case 101: Stats.MaxHealth += 20.0; break;
		case 102: Stats.MaxHealth += 30.0; break;
		case 103: Stats.HealthRegenPerSecond += 1.5; break;
		case 104: Stats.MaxHealth += 50.0; break;
		case 201: Stats.WebRangeScale *= 1.15; break;
		case 202: Stats.SwingSpeedScale *= 1.08; break;
		case 203: Stats.SwingSpeedScale *= 1.10; break;
		case 301: Stats.WebZipCooldownScale *= 0.80; break;
		case 302: Stats.SwingSpeedScale *= 1.08; break;
		case 303: Stats.AirTrickBonusXP += 0.25; break;
		case 304: Stats.SwingSpeedScale *= 1.08; break;
		case 401: Stats.ComboDamageScale *= 1.10; break;
		case 402: Stats.ComboDamageScale *= 1.10; break;
		case 403: Stats.StealthDamageScale *= 1.50; break;
		case 404: Stats.FinisherDamageScale *= 1.25; break;
		case 501: Stats.FocusMax += 25.0; break;
		case 502: Stats.FocusGainScale *= 1.20; break;
		case 503: Stats.PerfectDodgeFocusBonus += 15.0; break;
		case 504: Stats.FocusMax += 25.0; break;
		case 601: Stats.DodgeWindowScale *= 1.15; break;
		case 602: Stats.DamageReduction += 0.10; break;
		case 603: Stats.DodgeWindowScale *= 1.15; break;
		case 604: Stats.DamageReduction += 0.10; break;
		default: break;
		}
	}
	Stats.DamageReduction = FMath::Clamp(Stats.DamageReduction, 0.0, 0.8);
	return Stats;
}

FNPProgressionSave FNPHeroProgression::ExportSave() const
{
	FNPProgressionSave Save;
	Save.Level = Level;
	Save.XP = XP;
	Save.SkillPoints = SkillPoints;
	Save.UnlockedSkillIds = UnlockedSkillIds;
	Save.UnlockedCostumeIds = UnlockedCostumeIds;
	Save.EquippedCostumeId = EquippedCostumeId;
	Save.Collectibles = Collectibles;
	return Save;
}

void FNPHeroProgression::ImportSave(const FNPProgressionSave& Save)
{
	Reset();
	Level = FMath::Clamp(Save.Level, 1, GetMaxLevel());
	XP = FMath::Max(0, Save.XP);
	if (Level >= GetMaxLevel())
	{
		XP = 0;
	}
	else if (XP >= GetXPRequiredForLevel(Level))
	{
		XP = GetXPRequiredForLevel(Level) - 1;
	}
	SkillPoints = FMath::Max(0, Save.SkillPoints);

	for (int32 SkillId : Save.UnlockedSkillIds)
	{
		const FNPSkillDef* Skill = FindSkill(SkillId);
		if (Skill == nullptr || IsSkillUnlocked(SkillId))
		{
			continue;
		}
		// A saved tree must be internally consistent: keep a skill only when its prerequisite is present.
		if (Skill->PrerequisiteId != 0 && !IsSkillUnlocked(Skill->PrerequisiteId))
		{
			continue;
		}
		UnlockedSkillIds.push_back(SkillId);
	}
	std::sort(UnlockedSkillIds.begin(), UnlockedSkillIds.end());

	for (int32 CostumeId : Save.UnlockedCostumeIds)
	{
		if (FindCostume(CostumeId) != nullptr && !IsCostumeUnlocked(CostumeId))
		{
			UnlockedCostumeIds.push_back(CostumeId);
		}
	}
	std::sort(UnlockedCostumeIds.begin(), UnlockedCostumeIds.end());

	EquippedCostumeId = IsCostumeUnlocked(Save.EquippedCostumeId) ? Save.EquippedCostumeId : 1;
	Collectibles = FMath::Max(0, Save.Collectibles);
}
