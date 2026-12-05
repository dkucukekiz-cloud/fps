// Host-side tests: hero progression (XP, levels, skills, costumes).

#include "CoreMinimal.h" // host shim

#include <set>
#include <vector>

#include "Sim/NPProgression.h"

#include "test_framework.h"

NP_TEST(Progression_XPCurveIsMonotonic)
{
	int32 Previous = FNPHeroProgression::GetXPRequiredForLevel(1);
	CHECK(Previous > 0);
	for (int32 Level = 2; Level <= FNPHeroProgression::GetMaxLevel(); ++Level)
	{
		const int32 Required = FNPHeroProgression::GetXPRequiredForLevel(Level);
		CHECK(Required > Previous);
		Previous = Required;
	}
	CHECK(FNPHeroProgression::GetTotalXPForLevel(1) == 0);
	CHECK(FNPHeroProgression::GetTotalXPForLevel(2) == FNPHeroProgression::GetXPRequiredForLevel(1));
}

NP_TEST(Progression_TotalXPForLevelMatchesSum)
{
	for (int32 Level : { 1, 2, 5, 10, 25, 40 })
	{
		int32 Sum = 0;
		for (int32 Current = 1; Current < Level; ++Current)
		{
			Sum += FNPHeroProgression::GetXPRequiredForLevel(Current);
		}
		CHECK(FNPHeroProgression::GetTotalXPForLevel(Level) == Sum);
	}
}

NP_TEST(Progression_AddXPLevelsUpAndGrantsPoints)
{
	FNPHeroProgression Progression;
	CHECK(Progression.GetLevel() == 1);
	CHECK(Progression.GetXP() == 0);
	CHECK(Progression.GetSkillPoints() == 0);

	// Nothing happens below the threshold.
	CHECK(Progression.AddXP(FNPHeroProgression::GetXPRequiredForLevel(1) - 1) == 0);
	CHECK(Progression.GetLevel() == 1);

	// Exactly the threshold: one level, one point, no remainder.
	CHECK(Progression.AddXP(1) == 1);
	CHECK(Progression.GetLevel() == 2);
	CHECK(Progression.GetXP() == 0);
	CHECK(Progression.GetSkillPoints() == 1);

	// A large grant can cross several levels.
	const int32 Gained = Progression.AddXP(100000);
	CHECK(Gained >= 5);
	CHECK(Progression.GetLevel() == 2 + Gained);
	CHECK(Progression.GetSkillPoints() == 1 + Gained);
	CHECK(Progression.GetXP() >= 0);
	CHECK(Progression.GetXP() < FNPHeroProgression::GetXPRequiredForLevel(Progression.GetLevel()));

	// Zero and negative grants do nothing.
	CHECK(Progression.AddXP(0) == 0);
	CHECK(Progression.AddXP(-50) == 0);
}

NP_TEST(Progression_MaxLevelCaps)
{
	FNPHeroProgression Progression;
	Progression.AddXP(100000000);
	CHECK(Progression.GetLevel() == FNPHeroProgression::GetMaxLevel());
	CHECK(Progression.GetXP() == 0);
	CHECK(Progression.GetXPToNextLevel() == 0);
	CHECK(Progression.AddXP(5000) == 0);
	CHECK(Progression.GetLevel() == FNPHeroProgression::GetMaxLevel());
}

NP_TEST(Progression_SkillTreeIsValid)
{
	const std::vector<FNPSkillDef>& Skills = FNPHeroProgression::GetSkillCatalog();
	CHECK(Skills.size() == 23);

	std::set<int32> Ids;
	std::set<int32> BranchSeen;
	for (const FNPSkillDef& Skill : Skills)
	{
		CHECK(Ids.insert(Skill.Id).second);
		CHECK(Skill.Cost >= 1);
		CHECK(Skill.Tier >= 1 && Skill.Tier <= 3);
		CHECK(!Skill.Code.empty());
		CHECK(!Skill.Name.empty());
		BranchSeen.insert(static_cast<int32>(Skill.Branch));
		if (Skill.PrerequisiteId != 0)
		{
			const FNPSkillDef* Prerequisite = FNPHeroProgression::FindSkill(Skill.PrerequisiteId);
			CHECK(Prerequisite != nullptr);
			if (Prerequisite != nullptr)
			{
				CHECK(Prerequisite->Tier < Skill.Tier);
				CHECK(Prerequisite->Branch == Skill.Branch);
				CHECK(Prerequisite->Id < Skill.Id);
			}
		}
	}
	CHECK(BranchSeen.size() == 6);
	CHECK(FNPHeroProgression::FindSkill(999) == nullptr);

	// The points a player can ever earn (levels + story acts) exactly cover the whole tree.
	const int32 PointsFromLevels = FNPHeroProgression::GetMaxLevel() - 1;
	const int32 PointsFromActs = 4 * FNPHeroProgression::GetActCompletionSkillPoints();
	CHECK(FNPHeroProgression::GetTotalSkillCost() == PointsFromLevels + PointsFromActs);
}

NP_TEST(Progression_SkillUnlockRules)
{
	FNPHeroProgression Progression;

	// No points yet.
	CHECK(!Progression.CanUnlockSkill(101));
	CHECK(!Progression.UnlockSkill(101));

	Progression.GrantSkillPoints(3);
	CHECK(Progression.GetSkillPoints() == 3);

	// Unknown skill.
	CHECK(!Progression.UnlockSkill(999));

	// Tier 2 needs its prerequisite.
	CHECK(!Progression.CanUnlockSkill(102));
	CHECK(Progression.UnlockSkill(101));
	CHECK(Progression.GetSkillPoints() == 2);
	CHECK(Progression.IsSkillUnlocked(101));

	// No double unlock.
	CHECK(!Progression.UnlockSkill(101));
	CHECK(Progression.GetSkillPoints() == 2);

	CHECK(Progression.UnlockSkill(102));
	CHECK(Progression.GetSkillPoints() == 0);

	// Not enough points for a tier 3 skill.
	CHECK(!Progression.CanUnlockSkill(104));
	Progression.GrantSkillPoints(-5); // negative grants are ignored
	CHECK(Progression.GetSkillPoints() == 0);
	CHECK(Progression.GetUnlockedSkillCount() == 2);
}

NP_TEST(Progression_StatsReflectSkills)
{
	FNPHeroProgression Progression;
	FNPHeroStats Base = Progression.ComputeStats();
	CHECK_NEAR(Base.MaxHealth, 100.0, 1.0e-9);
	CHECK_NEAR(Base.FocusMax, 100.0, 1.0e-9);
	CHECK_NEAR(Base.DamageReduction, 0.0, 1.0e-9);
	CHECK_NEAR(Base.SwingSpeedScale, 1.0, 1.0e-9);

	Progression.GrantSkillPoints(100);
	CHECK(Progression.UnlockSkill(101));
	CHECK(Progression.UnlockSkill(102));
	CHECK(Progression.UnlockSkill(103));
	CHECK(Progression.UnlockSkill(201));
	CHECK(Progression.UnlockSkill(202));
	CHECK(Progression.UnlockSkill(501));
	CHECK(Progression.UnlockSkill(601));
	CHECK(Progression.UnlockSkill(602));
	CHECK(Progression.UnlockSkill(603));
	CHECK(!Progression.UnlockSkill(403)); // needs 401
	CHECK(Progression.UnlockSkill(401));
	CHECK(Progression.UnlockSkill(403));

	const FNPHeroStats Stats = Progression.ComputeStats();
	CHECK_NEAR(Stats.MaxHealth, 150.0, 1.0e-9);
	CHECK_NEAR(Stats.HealthRegenPerSecond, 1.5, 1.0e-9);
	CHECK_NEAR(Stats.WebRangeScale, 1.15, 1.0e-9);
	CHECK_NEAR(Stats.SwingSpeedScale, 1.08, 1.0e-9);
	CHECK_NEAR(Stats.FocusMax, 125.0, 1.0e-9);
	CHECK_NEAR(Stats.DodgeWindowScale, 1.15 * 1.15, 1.0e-9);
	CHECK_NEAR(Stats.DamageReduction, 0.10, 1.0e-9);
	CHECK_NEAR(Stats.StealthDamageScale, 1.5, 1.0e-9);

	// Damage reduction is capped.
	Progression.GrantSkillPoints(100);
	CHECK(Progression.UnlockSkill(604));
	CHECK(Progression.ComputeStats().DamageReduction <= 0.8);
}

NP_TEST(Progression_CostumeUnlockRules)
{
	FNPHeroProgression Progression;
	CHECK(Progression.IsCostumeUnlocked(1));
	CHECK(Progression.GetEquippedCostumeId() == 1);

	// Mission based costume (needs 8 completed missions).
	CHECK(!Progression.CanUnlockCostume(2, 7));
	CHECK(!Progression.UnlockCostume(2, 7));
	CHECK(Progression.UnlockCostume(2, 8));

	// Collectible based costume.
	CHECK(!Progression.CanUnlockCostume(3, 31));
	Progression.AddCollectibles(25);
	CHECK(Progression.UnlockCostume(3, 31));

	// Level based costume.
	CHECK(!Progression.CanUnlockCostume(4, 31));
	Progression.AddXP(FNPHeroProgression::GetTotalXPForLevel(20));
	CHECK(Progression.GetLevel() == 20);
	CHECK(Progression.UnlockCostume(4, 31));

	// Skill count based costume.
	CHECK(!Progression.CanUnlockCostume(5, 31));
	Progression.GrantSkillPoints(40);
	for (const FNPSkillDef& Skill : FNPHeroProgression::GetSkillCatalog())
	{
		if (Skill.Tier == 1)
		{
			Progression.UnlockSkill(Skill.Id);
		}
	}
	CHECK(Progression.GetUnlockedSkillCount() == 6);
	CHECK(!Progression.CanUnlockCostume(5, 31));

	// Equipping requires the costume to be unlocked.
	CHECK(!Progression.EquipCostume(6));
	CHECK(Progression.EquipCostume(2));
	CHECK(Progression.GetEquippedCostumeId() == 2);
	CHECK(!Progression.UnlockCostume(2, 31)); // already unlocked
	CHECK(FNPHeroProgression::FindCostume(99) == nullptr);
}

NP_TEST(Progression_SaveRoundTrip)
{
	FNPHeroProgression Progression;
	Progression.AddXP(5000);
	Progression.GrantSkillPoints(10);
	Progression.UnlockSkill(101);
	Progression.UnlockSkill(201);
	Progression.UnlockSkill(301);
	Progression.AddCollectibles(12);
	CHECK(!Progression.UnlockCostume(3, 0));
	Progression.AddCollectibles(13);
	CHECK(Progression.UnlockCostume(3, 0));
	CHECK(Progression.EquipCostume(3));

	const FNPProgressionSave Save = Progression.ExportSave();
	FNPHeroProgression Restored;
	Restored.ImportSave(Save);

	CHECK(Restored.GetLevel() == Progression.GetLevel());
	CHECK(Restored.GetXP() == Progression.GetXP());
	CHECK(Restored.GetSkillPoints() == Progression.GetSkillPoints());
	CHECK(Restored.GetUnlockedSkillCount() == 3);
	CHECK(Restored.IsSkillUnlocked(201));
	CHECK(Restored.GetCollectibles() == 25);
	CHECK(Restored.GetEquippedCostumeId() == 3);
	CHECK_NEAR(Restored.ComputeStats().MaxHealth, Progression.ComputeStats().MaxHealth, 1.0e-9);
}

NP_TEST(Progression_ImportRejectsInconsistentSave)
{
	// A skill whose prerequisite is missing is dropped.
	FNPProgressionSave Save;
	Save.Level = 5;
	Save.XP = 10;
	Save.SkillPoints = 4;
	Save.UnlockedSkillIds = { 102, 104, 201 };
	Save.UnlockedCostumeIds = { 1, 77 };
	Save.EquippedCostumeId = 77;
	Save.Collectibles = -5;

	FNPHeroProgression Progression;
	Progression.ImportSave(Save);
	CHECK(Progression.IsSkillUnlocked(201));
	CHECK(!Progression.IsSkillUnlocked(102));
	CHECK(!Progression.IsSkillUnlocked(104));
	CHECK(Progression.GetUnlockedSkillCount() == 1);
	CHECK(Progression.GetCollectibles() == 0);
	// Unknown costume ids are ignored and the equipped costume falls back to the default.
	CHECK(Progression.IsCostumeUnlocked(1));
	CHECK(Progression.GetEquippedCostumeId() == 1);

	// Out-of-range values are clamped.
	FNPProgressionSave Wild;
	Wild.Level = 500;
	Wild.XP = 99999999;
	Wild.SkillPoints = -3;
	FNPHeroProgression Clamped;
	Clamped.ImportSave(Wild);
	CHECK(Clamped.GetLevel() == FNPHeroProgression::GetMaxLevel());
	CHECK(Clamped.GetXP() == 0);
	CHECK(Clamped.GetSkillPoints() == 0);
}
