// Story missions, objectives and side activities. See NPMissionGraph.h.

#include "Sim/NPMissionGraph.h"
#include "Sim/NPRandom.h"

#include <algorithm>
#include <initializer_list>

namespace NPMissionPrivate
{
	FNPMissionObjectiveDef MakeObjective(int32 MissionId, int32 Index, ENPObjectiveKind Kind, const char* Title, int32 RequiredCount, bool bOptional = false)
	{
		FNPMissionObjectiveDef Objective;
		Objective.Id = MissionId * 100 + Index;
		Objective.Kind = Kind;
		Objective.Title = Title;
		Objective.RequiredCount = RequiredCount;
		Objective.bOptional = bOptional;
		return Objective;
	}

	void AddMission(
		std::vector<FNPMissionDef>& Missions,
		int32 Id,
		int32 Act,
		const char* Code,
		const char* Title,
		const char* Summary,
		ENPBossId Boss,
		std::initializer_list<FNPMissionObjectiveDef> Objectives)
	{
		FNPMissionDef Mission;
		Mission.Id = Id;
		Mission.Act = Act;
		Mission.Code = Code;
		Mission.Title = Title;
		Mission.Summary = Summary;
		Mission.Kind = ENPMissionKind::Main;
		if (Id > 1)
		{
			// The story is a single chain: every mission needs the previous one.
			Mission.Prerequisites.push_back(Id - 1);
		}
		Mission.Objectives.assign(Objectives.begin(), Objectives.end());
		Mission.RewardXP = 300 + 60 * Id + (Boss != ENPBossId::None ? 800 : 0);
		Mission.Boss = Boss;
		Missions.push_back(Mission);
	}

	std::vector<FNPMissionDef> BuildMainMissions()
	{
		std::vector<FNPMissionDef> Missions;
		Missions.reserve(31);

		// --- Act 1: Ilk Gece ------------------------------------------------------------------------
		AddMission(Missions, 1, 1, "A1_M01", "Çatıların Üstünde", "Şehirdeki ilk gece devriyesi: temel hareketler.", ENPBossId::None, {
			MakeObjective(1, 1, ENPObjectiveKind::ReachLocation, "Çatıya çık", 1),
			MakeObjective(1, 2, ENPObjectiveKind::Traversal, "Ağ ile sallan", 3),
			MakeObjective(1, 3, ENPObjectiveKind::ReachLocation, "Gözetleme kulesine var", 1) });
		AddMission(Missions, 2, 1, "A1_M02", "Sokak Mesaisi", "Bir soygunu durdur.", ENPBossId::None, {
			MakeObjective(2, 1, ENPObjectiveKind::ReachLocation, "Olay yerine git", 1),
			MakeObjective(2, 2, ENPObjectiveKind::DefeatEnemies, "Soyguncuları etkisiz hâle getir", 6),
			MakeObjective(2, 3, ENPObjectiveKind::DefeatEnemies, "Kaçanları yakala", 2, true) });
		AddMission(Missions, 3, 1, "A1_M03", "Telsiz", "Maya ile tanış ve ağ çekmeyi öğren.", ENPBossId::None, {
			MakeObjective(3, 1, ENPObjectiveKind::ReachLocation, "Maya'nın garajına git", 1),
			MakeObjective(3, 2, ENPObjectiveKind::Story, "Maya ile konuş", 1),
			MakeObjective(3, 3, ENPObjectiveKind::Traversal, "Ağ çekerek ilerle", 2) });
		AddMission(Missions, 4, 1, "A1_M04", "Baron'un Adamları", "Depoyu fark ettirmeden araştır.", ENPBossId::None, {
			MakeObjective(4, 1, ENPObjectiveKind::ReachLocation, "Depoya sız", 1),
			MakeObjective(4, 2, ENPObjectiveKind::Stealth, "Nöbetçileri fark ettirmeden geç", 3),
			MakeObjective(4, 3, ENPObjectiveKind::Investigate, "Kanıt topla", 2) });
		AddMission(Missions, 5, 1, "A1_M05", "Kamyon Konvoyu", "Silah konvoyunu durdur.", ENPBossId::None, {
			MakeObjective(5, 1, ENPObjectiveKind::Tail, "Konvoyu takip et", 1),
			MakeObjective(5, 2, ENPObjectiveKind::DefeatEnemies, "Konvoyu durdur", 8) });
		AddMission(Missions, 6, 1, "A1_M06", "Kaya Kulesi", "Baron Kaya ile ilk büyük çatışma.", ENPBossId::Kaya, {
			MakeObjective(6, 1, ENPObjectiveKind::ReachLocation, "Kaya Kulesi'ne gir", 1),
			MakeObjective(6, 2, ENPObjectiveKind::DefeatEnemies, "Korumaları yen", 10),
			MakeObjective(6, 3, ENPObjectiveKind::DefeatBoss, "Baron Kaya'yı yen", 1) });

		// --- Act 2: Kiskac ---------------------------------------------------------------------------
		AddMission(Missions, 7, 2, "A2_M07", "Kayıp Mühendis", "Kaybolan mühendislerin izini sür.", ENPBossId::None, {
			MakeObjective(7, 1, ENPObjectiveKind::Investigate, "İzleri incele", 3),
			MakeObjective(7, 2, ENPObjectiveKind::ReachLocation, "Son bilinen konuma git", 1),
			MakeObjective(7, 3, ENPObjectiveKind::Story, "Elena ile konuş", 1) });
		AddMission(Missions, 8, 2, "A2_M08", "Laboratuvar", "Dr. Aksoy'un laboratuvarını incele.", ENPBossId::None, {
			MakeObjective(8, 1, ENPObjectiveKind::Stealth, "Algılanmadan laboratuvara gir", 1),
			MakeObjective(8, 2, ENPObjectiveKind::Investigate, "Cihazları tara", 4),
			MakeObjective(8, 3, ENPObjectiveKind::DefeatEnemies, "Alarmı durdur", 4) });
		AddMission(Missions, 9, 2, "A2_M09", "Kollar", "Hastaneyi mekanik kollardan koru.", ENPBossId::None, {
			MakeObjective(9, 1, ENPObjectiveKind::Protect, "Hastaneyi koru", 1),
			MakeObjective(9, 2, ENPObjectiveKind::Survive, "Dalgalara dayan", 3),
			MakeObjective(9, 3, ENPObjectiveKind::DefeatEnemies, "Saldırganları etkisiz hâle getir", 12) });
		AddMission(Missions, 10, 2, "A2_M10", "Metro Hattı", "Tüneldeki kaçak aracı takip et.", ENPBossId::None, {
			MakeObjective(10, 1, ENPObjectiveKind::Tail, "Aracı takip et", 1),
			MakeObjective(10, 2, ENPObjectiveKind::Race, "Çıkışa zamanında var", 1),
			MakeObjective(10, 3, ENPObjectiveKind::DefeatEnemies, "Engelleri aş", 5) });
		AddMission(Missions, 11, 2, "A2_M11", "İnşaat Alanı", "Rehineleri kurtar.", ENPBossId::None, {
			MakeObjective(11, 1, ENPObjectiveKind::Rescue, "Rehineleri kurtar", 4),
			MakeObjective(11, 2, ENPObjectiveKind::DefeatEnemies, "Gardiyanları yen", 8),
			MakeObjective(11, 3, ENPObjectiveKind::ReachLocation, "İnşaat alanından çık", 1) });
		AddMission(Missions, 12, 2, "A2_M12", "Kıskaç'ın Atölyesi", "Dr. Kıskaç ile çatışma.", ENPBossId::Kiska, {
			MakeObjective(12, 1, ENPObjectiveKind::ReachLocation, "Atölyeye ulaş", 1),
			MakeObjective(12, 2, ENPObjectiveKind::DefeatEnemies, "Atölyeyi temizle", 8),
			MakeObjective(12, 3, ENPObjectiveKind::DefeatBoss, "Dr. Kıskaç'ı yen", 1) });
		AddMission(Missions, 13, 2, "A2_M13", "Sonuç Raporu", "Elena ile buluş ve raporu paylaş.", ENPBossId::None, {
			MakeObjective(13, 1, ENPObjectiveKind::Story, "Elena ile buluş", 1),
			MakeObjective(13, 2, ENPObjectiveKind::Collect, "Raporu teslim et", 1) });

		// --- Act 3: Gokten Gelen ---------------------------------------------------------------------
		AddMission(Missions, 14, 3, "A3_M14", "Kargo Uçakları", "Hava kargosunu koru.", ENPBossId::None, {
			MakeObjective(14, 1, ENPObjectiveKind::Protect, "Kargoyu koru", 1),
			MakeObjective(14, 2, ENPObjectiveKind::DefeatEnemies, "Dronları düşür", 10),
			MakeObjective(14, 3, ENPObjectiveKind::ReachLocation, "İniş pistine dön", 1) });
		AddMission(Missions, 15, 3, "A3_M15", "Çatı Takibi", "Akbaba'yı çatılarda takip et.", ENPBossId::None, {
			MakeObjective(15, 1, ENPObjectiveKind::Race, "Akbaba'yı takip et", 1),
			MakeObjective(15, 2, ENPObjectiveKind::Traversal, "Çatıdan çatıya git", 5),
			MakeObjective(15, 3, ENPObjectiveKind::ReachLocation, "İniş noktasına var", 1) });
		AddMission(Missions, 16, 3, "A3_M16", "Enerji Hattı", "Şebekeyi kurtar.", ENPBossId::None, {
			MakeObjective(16, 1, ENPObjectiveKind::Sabotage, "Şalterleri kapat", 4),
			MakeObjective(16, 2, ENPObjectiveKind::DefeatEnemies, "Sabotajcıları durdur", 8),
			MakeObjective(16, 3, ENPObjectiveKind::Protect, "Trafo merkezini koru", 1) });
		AddMission(Missions, 17, 3, "A3_M17", "Köprü", "Sivilleri tahliye et.", ENPBossId::None, {
			MakeObjective(17, 1, ENPObjectiveKind::Evacuate, "Sivilleri tahliye et", 6),
			MakeObjective(17, 2, ENPObjectiveKind::DefeatEnemies, "Köprüdeki saldırganları yen", 10),
			MakeObjective(17, 3, ENPObjectiveKind::Protect, "Köprüyü ayakta tut", 1) });
		AddMission(Missions, 18, 3, "A3_M18", "Fırtına", "Fırtınalı gecede Akbaba ile çatışma.", ENPBossId::Akbaba, {
			MakeObjective(18, 1, ENPObjectiveKind::ReachLocation, "Çatıya çık", 1),
			MakeObjective(18, 2, ENPObjectiveKind::DefeatEnemies, "Dronları temizle", 6),
			MakeObjective(18, 3, ENPObjectiveKind::DefeatBoss, "Akbaba'yı yen", 1) });
		AddMission(Missions, 19, 3, "A3_M19", "Kanatlar Kırık", "Akbaba'nın teknolojisini incele.", ENPBossId::None, {
			MakeObjective(19, 1, ENPObjectiveKind::Investigate, "Teknolojiyi incele", 3),
			MakeObjective(19, 2, ENPObjectiveKind::Story, "Maya'ya rapor ver", 1) });

		// --- Act 4: Golge ----------------------------------------------------------------------------
		AddMission(Missions, 20, 4, "A4_M20", "Karanlık Sokaklar", "Kesinti sırasındaki pusuyu aş.", ENPBossId::None, {
			MakeObjective(20, 1, ENPObjectiveKind::Stealth, "Pusuyu fark ettirmeden geç", 1),
			MakeObjective(20, 2, ENPObjectiveKind::DefeatEnemies, "Gölge'nin adamlarını yen", 6),
			MakeObjective(20, 3, ENPObjectiveKind::Survive, "Karanlıkta dayan", 1) });
		AddMission(Missions, 21, 4, "A4_M21", "Hapishane", "Kaçanları yakala.", ENPBossId::None, {
			MakeObjective(21, 1, ENPObjectiveKind::Tail, "Kaçanları takip et", 1),
			MakeObjective(21, 2, ENPObjectiveKind::DefeatEnemies, "Kaçanları yakala", 8),
			MakeObjective(21, 3, ENPObjectiveKind::Rescue, "Rehineleri kurtar", 2) });
		AddMission(Missions, 22, 4, "A4_M22", "Silah Kaçakçıları", "Limanı incele.", ENPBossId::None, {
			MakeObjective(22, 1, ENPObjectiveKind::Stealth, "Limana sız", 1),
			MakeObjective(22, 2, ENPObjectiveKind::Investigate, "Konteynerleri tara", 3),
			MakeObjective(22, 3, ENPObjectiveKind::DefeatEnemies, "Kaçakçıları durdur", 6) });
		AddMission(Missions, 23, 4, "A4_M23", "Tuzak", "Dalga dalga gelen saldırıya dayan.", ENPBossId::None, {
			MakeObjective(23, 1, ENPObjectiveKind::Survive, "Dalgalara dayan", 5),
			MakeObjective(23, 2, ENPObjectiveKind::DefeatEnemies, "Saldırganları etkisiz hâle getir", 15) });
		AddMission(Missions, 24, 4, "A4_M24", "Gölge'nin İni", "Gölge ile çatışma.", ENPBossId::Golge, {
			MakeObjective(24, 1, ENPObjectiveKind::ReachLocation, "Depoya gir", 1),
			MakeObjective(24, 2, ENPObjectiveKind::DefeatEnemies, "Depoyu temizle", 8),
			MakeObjective(24, 3, ENPObjectiveKind::DefeatBoss, "Gölge'yi yen", 1) });
		AddMission(Missions, 25, 4, "A4_M25", "İhanet", "İhaneti ortaya çıkar.", ENPBossId::None, {
			MakeObjective(25, 1, ENPObjectiveKind::Story, "Elena ile yüzleş", 1),
			MakeObjective(25, 2, ENPObjectiveKind::Investigate, "Kanıtları bul", 2),
			MakeObjective(25, 3, ENPObjectiveKind::ReachLocation, "Gizli toplantı yerine git", 1) });

		// --- Act 5: Gece Devriyesi -------------------------------------------------------------------
		AddMission(Missions, 26, 5, "A5_M26", "Mimar", "Şehir genelinde kesinti başlar.", ENPBossId::None, {
			MakeObjective(26, 1, ENPObjectiveKind::Story, "Maya ile konuş", 1),
			MakeObjective(26, 2, ENPObjectiveKind::ReachLocation, "Mimar'ın kulesine git", 1),
			MakeObjective(26, 3, ENPObjectiveKind::DefeatEnemies, "Kule girişini tutanları yen", 10) });
		AddMission(Missions, 27, 5, "A5_M27", "Şebeke", "Enerjiyi geri getir.", ENPBossId::None, {
			MakeObjective(27, 1, ENPObjectiveKind::Sabotage, "Jeneratörleri kapat", 5),
			MakeObjective(27, 2, ENPObjectiveKind::DefeatEnemies, "Bölge savunmalarını kır", 12),
			MakeObjective(27, 3, ENPObjectiveKind::Protect, "Ana hattı koru", 1) });
		AddMission(Missions, 28, 5, "A5_M28", "Kuleye Tırmanış", "Kuleye tırman.", ENPBossId::None, {
			MakeObjective(28, 1, ENPObjectiveKind::Climb, "Kuleye tırman", 1),
			MakeObjective(28, 2, ENPObjectiveKind::DefeatEnemies, "Katları temizle", 14),
			MakeObjective(28, 3, ENPObjectiveKind::ReachLocation, "Zirveye ulaş", 1) });
		AddMission(Missions, 29, 5, "A5_M29", "Son Çağrı", "Karakol ve hastaneyi koru.", ENPBossId::None, {
			MakeObjective(29, 1, ENPObjectiveKind::Protect, "Karakolu ve hastaneyi koru", 2),
			MakeObjective(29, 2, ENPObjectiveKind::DefeatEnemies, "Saldırıyı püskürt", 16),
			MakeObjective(29, 3, ENPObjectiveKind::Rescue, "Mahsur kalanları kurtar", 3) });
		AddMission(Missions, 30, 5, "A5_M30", "Zirve", "Mimar ile son savaş.", ENPBossId::Mimar, {
			MakeObjective(30, 1, ENPObjectiveKind::ReachLocation, "Zirve platformuna çık", 1),
			MakeObjective(30, 2, ENPObjectiveKind::DefeatEnemies, "Dron sürülerini dağıt", 10),
			MakeObjective(30, 3, ENPObjectiveKind::DefeatBoss, "Mimar'ı yen", 1) });
		AddMission(Missions, 31, 5, "A5_M31", "Şafak", "Şehri kurtar.", ENPBossId::None, {
			MakeObjective(31, 1, ENPObjectiveKind::Story, "Şehri kurtar", 1),
			MakeObjective(31, 2, ENPObjectiveKind::Story, "Şafak sahnesi", 1) });

		return Missions;
	}
}

// ---------------------------------------------------------------------------------------------------
// FNPMissionTracker
// ---------------------------------------------------------------------------------------------------

FNPMissionTracker::FNPMissionTracker()
{
	Reset();
}

void FNPMissionTracker::Reset()
{
	CompletedMissionIds.clear();
	ActiveMissionId = 0;
	ActiveObjectiveCounts.clear();
}

const std::vector<FNPMissionDef>& FNPMissionTracker::GetMainMissions()
{
	static const std::vector<FNPMissionDef> Missions = NPMissionPrivate::BuildMainMissions();
	return Missions;
}

const FNPMissionDef* FNPMissionTracker::FindMission(int32 MissionId)
{
	for (const FNPMissionDef& Mission : GetMainMissions())
	{
		if (Mission.Id == MissionId)
		{
			return &Mission;
		}
	}
	return nullptr;
}

const std::vector<int32>& FNPMissionTracker::GetActFinaleMissions()
{
	static const std::vector<int32> Finales = { 6, 13, 19, 25, 31 };
	return Finales;
}

bool FNPMissionTracker::IsCompleted(int32 MissionId) const
{
	return std::binary_search(CompletedMissionIds.begin(), CompletedMissionIds.end(), MissionId);
}

ENPMissionState FNPMissionTracker::GetMissionState(int32 MissionId) const
{
	const FNPMissionDef* Mission = FindMission(MissionId);
	if (Mission == nullptr)
	{
		return ENPMissionState::Locked;
	}
	if (IsCompleted(MissionId))
	{
		return ENPMissionState::Completed;
	}
	if (MissionId == ActiveMissionId)
	{
		return ENPMissionState::Active;
	}
	for (int32 Prerequisite : Mission->Prerequisites)
	{
		if (!IsCompleted(Prerequisite))
		{
			return ENPMissionState::Locked;
		}
	}
	return ENPMissionState::Available;
}

bool FNPMissionTracker::CanStartMission(int32 MissionId) const
{
	return ActiveMissionId == 0 && GetMissionState(MissionId) == ENPMissionState::Available;
}

bool FNPMissionTracker::StartMission(int32 MissionId)
{
	if (!CanStartMission(MissionId))
	{
		return false;
	}
	const FNPMissionDef* Mission = FindMission(MissionId);
	ActiveMissionId = MissionId;
	ActiveObjectiveCounts.assign(Mission->Objectives.size(), 0);
	return true;
}

const FNPMissionDef* FNPMissionTracker::GetActiveMission() const
{
	return (ActiveMissionId != 0) ? FindMission(ActiveMissionId) : nullptr;
}

int32 FNPMissionTracker::GetObjectiveProgress(int32 ObjectiveId) const
{
	const FNPMissionDef* Mission = GetActiveMission();
	if (Mission == nullptr)
	{
		return 0;
	}
	for (size_t Index = 0; Index < Mission->Objectives.size(); ++Index)
	{
		if (Mission->Objectives[Index].Id == ObjectiveId && Index < ActiveObjectiveCounts.size())
		{
			return ActiveObjectiveCounts[Index];
		}
	}
	return 0;
}

bool FNPMissionTracker::IsObjectiveComplete(int32 ObjectiveId) const
{
	const FNPMissionDef* Mission = GetActiveMission();
	if (Mission == nullptr)
	{
		return false;
	}
	for (const FNPMissionObjectiveDef& Objective : Mission->Objectives)
	{
		if (Objective.Id == ObjectiveId)
		{
			return GetObjectiveProgress(ObjectiveId) >= Objective.RequiredCount;
		}
	}
	return false;
}

bool FNPMissionTracker::IsActiveMissionComplete() const
{
	const FNPMissionDef* Mission = GetActiveMission();
	if (Mission == nullptr)
	{
		return false;
	}
	for (size_t Index = 0; Index < Mission->Objectives.size(); ++Index)
	{
		const FNPMissionObjectiveDef& Objective = Mission->Objectives[Index];
		if (Objective.bOptional)
		{
			continue;
		}
		if (Index >= ActiveObjectiveCounts.size() || ActiveObjectiveCounts[Index] < Objective.RequiredCount)
		{
			return false;
		}
	}
	return true;
}

bool FNPMissionTracker::ReportObjectiveProgress(int32 ObjectiveId, int32 Amount)
{
	const FNPMissionDef* Mission = GetActiveMission();
	if (Mission == nullptr || Amount <= 0)
	{
		return false;
	}
	for (size_t Index = 0; Index < Mission->Objectives.size(); ++Index)
	{
		const FNPMissionObjectiveDef& Objective = Mission->Objectives[Index];
		if (Objective.Id != ObjectiveId)
		{
			continue;
		}
		if (Index >= ActiveObjectiveCounts.size())
		{
			return false;
		}
		const int32 Before = ActiveObjectiveCounts[Index];
		if (Before >= Objective.RequiredCount)
		{
			return false;
		}
		const int32 After = FMath::Min(Objective.RequiredCount, Before + Amount);
		ActiveObjectiveCounts[Index] = After;
		return After >= Objective.RequiredCount;
	}
	return false;
}

int32 FNPMissionTracker::ReportEvent(ENPObjectiveKind Kind, int32 Amount)
{
	const FNPMissionDef* Mission = GetActiveMission();
	if (Mission == nullptr || Amount <= 0)
	{
		return 0;
	}
	int32 Advanced = 0;
	for (size_t Index = 0; Index < Mission->Objectives.size(); ++Index)
	{
		const FNPMissionObjectiveDef& Objective = Mission->Objectives[Index];
		if (Objective.Kind != Kind || Index >= ActiveObjectiveCounts.size())
		{
			continue;
		}
		if (ActiveObjectiveCounts[Index] >= Objective.RequiredCount)
		{
			continue;
		}
		ActiveObjectiveCounts[Index] = FMath::Min(Objective.RequiredCount, ActiveObjectiveCounts[Index] + Amount);
		++Advanced;
	}
	return Advanced;
}

int32 FNPMissionTracker::CompleteActiveMission()
{
	const FNPMissionDef* Mission = GetActiveMission();
	if (Mission == nullptr || !IsActiveMissionComplete())
	{
		return 0;
	}
	CompletedMissionIds.push_back(Mission->Id);
	std::sort(CompletedMissionIds.begin(), CompletedMissionIds.end());
	CompletedMissionIds.erase(std::unique(CompletedMissionIds.begin(), CompletedMissionIds.end()), CompletedMissionIds.end());
	ActiveMissionId = 0;
	ActiveObjectiveCounts.clear();
	return Mission->RewardXP;
}

void FNPMissionTracker::FailActiveMission()
{
	ActiveMissionId = 0;
	ActiveObjectiveCounts.clear();
}

int32 FNPMissionTracker::GetCompletedMainMissionCount() const
{
	return static_cast<int32>(CompletedMissionIds.size());
}

int32 FNPMissionTracker::GetCompletedActCount() const
{
	int32 Count = 0;
	for (int32 Finale : GetActFinaleMissions())
	{
		if (IsCompleted(Finale))
		{
			++Count;
		}
	}
	return Count;
}

int32 FNPMissionTracker::GetCurrentAct() const
{
	for (const FNPMissionDef& Mission : GetMainMissions())
	{
		if (!IsCompleted(Mission.Id))
		{
			return Mission.Act;
		}
	}
	return 6;
}

bool FNPMissionTracker::IsStoryComplete() const
{
	return GetCompletedMainMissionCount() >= static_cast<int32>(GetMainMissions().size());
}

FNPMissionProgress FNPMissionTracker::ExportProgress() const
{
	FNPMissionProgress Progress;
	Progress.CompletedMissionIds = CompletedMissionIds;
	Progress.ActiveMissionId = ActiveMissionId;
	Progress.ActiveObjectiveCounts = ActiveObjectiveCounts;
	return Progress;
}

void FNPMissionTracker::ImportProgress(const FNPMissionProgress& Progress)
{
	Reset();
	for (int32 MissionId : Progress.CompletedMissionIds)
	{
		if (FindMission(MissionId) != nullptr && !IsCompleted(MissionId))
		{
			CompletedMissionIds.push_back(MissionId);
		}
	}
	std::sort(CompletedMissionIds.begin(), CompletedMissionIds.end());

	// The active mission is only restored when it is consistent with the completed set.
	const FNPMissionDef* Mission = FindMission(Progress.ActiveMissionId);
	if (Mission != nullptr && !IsCompleted(Progress.ActiveMissionId))
	{
		bool bPrerequisitesMet = true;
		for (int32 Prerequisite : Mission->Prerequisites)
		{
			if (!IsCompleted(Prerequisite))
			{
				bPrerequisitesMet = false;
				break;
			}
		}
		if (bPrerequisitesMet)
		{
			ActiveMissionId = Progress.ActiveMissionId;
			ActiveObjectiveCounts.assign(Mission->Objectives.size(), 0);
			for (size_t Index = 0; Index < Mission->Objectives.size() && Index < Progress.ActiveObjectiveCounts.size(); ++Index)
			{
				ActiveObjectiveCounts[Index] = FMath::Clamp(Progress.ActiveObjectiveCounts[Index], 0, Mission->Objectives[Index].RequiredCount);
			}
		}
	}
}

// ---------------------------------------------------------------------------------------------------
// FNPSideActivityDirector
// ---------------------------------------------------------------------------------------------------

FNPSideActivityDirector::FNPSideActivityDirector()
{
	Reset();
}

void FNPSideActivityDirector::Reset()
{
	Active.clear();
	NextInstanceId = 1;
	TimeSinceLastSpawn = 0.0;
	ResolvedCount = 0;
	SucceededCount = 0;
	CollectiblesFound = 0;
}

const char* FNPSideActivityDirector::GetKindLabel(ENPSideActivityKind Kind)
{
	switch (Kind)
	{
	case ENPSideActivityKind::Crime: return "Suç olayı";
	case ENPSideActivityKind::HostageRescue: return "Rehine kurtarma";
	case ENPSideActivityKind::Tail: return "Takip";
	case ENPSideActivityKind::Stealth: return "Gizlilik";
	case ENPSideActivityKind::TimeTrial: return "Zaman yarışı";
	case ENPSideActivityKind::Investigation: return "Araştırma";
	case ENPSideActivityKind::Collectible: return "Koleksiyon";
	case ENPSideActivityKind::CityEvent: return "Şehir olayı";
	default: return "Bilinmiyor";
	}
}

int32 FNPSideActivityDirector::GetXP(ENPSideActivityKind Kind)
{
	switch (Kind)
	{
	case ENPSideActivityKind::Crime: return 150;
	case ENPSideActivityKind::HostageRescue: return 200;
	case ENPSideActivityKind::Tail: return 175;
	case ENPSideActivityKind::Stealth: return 200;
	case ENPSideActivityKind::TimeTrial: return 125;
	case ENPSideActivityKind::Investigation: return 150;
	case ENPSideActivityKind::Collectible: return 75;
	case ENPSideActivityKind::CityEvent: return 250;
	default: return 100;
	}
}

double FNPSideActivityDirector::GetTimeLimitSeconds(ENPSideActivityKind Kind)
{
	switch (Kind)
	{
	case ENPSideActivityKind::Crime: return 240.0;
	case ENPSideActivityKind::HostageRescue: return 180.0;
	case ENPSideActivityKind::Tail: return 300.0;
	case ENPSideActivityKind::Stealth: return 0.0;
	case ENPSideActivityKind::TimeTrial: return 90.0;
	case ENPSideActivityKind::Investigation: return 0.0;
	case ENPSideActivityKind::Collectible: return 0.0;
	case ENPSideActivityKind::CityEvent: return 300.0;
	default: return 0.0;
	}
}

double FNPSideActivityDirector::GetSpawnWeight(ENPSideActivityKind Kind)
{
	switch (Kind)
	{
	case ENPSideActivityKind::Crime: return 0.30;
	case ENPSideActivityKind::HostageRescue: return 0.12;
	case ENPSideActivityKind::Tail: return 0.10;
	case ENPSideActivityKind::Stealth: return 0.10;
	case ENPSideActivityKind::TimeTrial: return 0.12;
	case ENPSideActivityKind::Investigation: return 0.08;
	case ENPSideActivityKind::Collectible: return 0.10;
	case ENPSideActivityKind::CityEvent: return 0.08;
	default: return 0.0;
	}
}

ENPSideActivityKind FNPSideActivityDirector::PickKind(FNPRandom& Random)
{
	const ENPSideActivityKind Kinds[] = {
		ENPSideActivityKind::Crime, ENPSideActivityKind::HostageRescue, ENPSideActivityKind::Tail, ENPSideActivityKind::Stealth,
		ENPSideActivityKind::TimeTrial, ENPSideActivityKind::Investigation, ENPSideActivityKind::Collectible, ENPSideActivityKind::CityEvent };
	const int32 NumKinds = static_cast<int32>(sizeof(Kinds) / sizeof(Kinds[0]));

	double Total = 0.0;
	for (int32 Index = 0; Index < NumKinds; ++Index)
	{
		Total += GetSpawnWeight(Kinds[Index]);
	}
	double Roll = Random.NextDouble() * Total;
	for (int32 Index = 0; Index < NumKinds; ++Index)
	{
		Roll -= GetSpawnWeight(Kinds[Index]);
		if (Roll < 0.0)
		{
			return Kinds[Index];
		}
	}
	return Kinds[NumKinds - 1];
}

FNPSideActivityTickResult FNPSideActivityDirector::Tick(double DeltaSeconds, const FVector& HeroPosition, FNPRandom& Random)
{
	FNPSideActivityTickResult Result;
	if (DeltaSeconds <= 0.0)
	{
		return Result;
	}

	// Age and retire.
	for (size_t Index = 0; Index < Active.size();)
	{
		FNPSideActivityInstance& Instance = Active[Index];
		Instance.ElapsedSeconds += DeltaSeconds;
		const double Limit = (Instance.TimeLimitSeconds > 0.0) ? Instance.TimeLimitSeconds : Config.MaxLifetimeSeconds;
		const bool bTimedOut = Instance.ElapsedSeconds > Limit;
		const double DeltaX = Instance.Location.X - HeroPosition.X;
		const double DeltaY = Instance.Location.Y - HeroPosition.Y;
		const bool bTooFar = FMath::Sqrt(DeltaX * DeltaX + DeltaY * DeltaY) > Config.DespawnRadius;
		if (bTimedOut || bTooFar)
		{
			Result.ExpiredIds.push_back(Instance.InstanceId);
			Active.erase(Active.begin() + static_cast<std::ptrdiff_t>(Index));
		}
		else
		{
			++Index;
		}
	}

	// Spawn.
	TimeSinceLastSpawn += DeltaSeconds;
	if (TimeSinceLastSpawn >= Config.SpawnIntervalSeconds && static_cast<int32>(Active.size()) < Config.MaxActive)
	{
		const double Angle = Random.Range(0.0, 6.283185307179586);
		const double Radius = Random.Range(Config.MinSpawnRadius, Config.MaxSpawnRadius);
		const FVector Location(
			HeroPosition.X + FMath::Cos(Angle) * Radius,
			HeroPosition.Y + FMath::Sin(Angle) * Radius,
			HeroPosition.Z);
		const bool bInsideWorld = FMath::Abs(Location.X) <= Config.WorldHalfExtentX && FMath::Abs(Location.Y) <= Config.WorldHalfExtentY;
		if (bInsideWorld)
		{
			FNPSideActivityInstance Instance;
			Instance.InstanceId = NextInstanceId++;
			Instance.Kind = PickKind(Random);
			Instance.Location = Location;
			Instance.TimeLimitSeconds = GetTimeLimitSeconds(Instance.Kind);
			Instance.ElapsedSeconds = 0.0;
			Active.push_back(Instance);
			Result.SpawnedIds.push_back(Instance.InstanceId);
			TimeSinceLastSpawn = 0.0;
		}
	}

	return Result;
}

int32 FNPSideActivityDirector::AddActivity(ENPSideActivityKind Kind, const FVector& Location, double TimeLimitSeconds)
{
	FNPSideActivityInstance Instance;
	Instance.InstanceId = NextInstanceId++;
	Instance.Kind = Kind;
	Instance.Location = Location;
	Instance.TimeLimitSeconds = (TimeLimitSeconds > 0.0) ? TimeLimitSeconds : GetTimeLimitSeconds(Kind);
	Instance.ElapsedSeconds = 0.0;
	Active.push_back(Instance);
	return Instance.InstanceId;
}

int32 FNPSideActivityDirector::Resolve(int32 InstanceId, bool bSucceeded)
{
	for (size_t Index = 0; Index < Active.size(); ++Index)
	{
		if (Active[Index].InstanceId != InstanceId)
		{
			continue;
		}
		const ENPSideActivityKind Kind = Active[Index].Kind;
		Active.erase(Active.begin() + static_cast<std::ptrdiff_t>(Index));
		++ResolvedCount;
		if (bSucceeded)
		{
			++SucceededCount;
			if (Kind == ENPSideActivityKind::Collectible)
			{
				++CollectiblesFound;
			}
			return GetXP(Kind);
		}
		return 0;
	}
	return 0;
}

const FNPSideActivityInstance* FNPSideActivityDirector::Find(int32 InstanceId) const
{
	for (const FNPSideActivityInstance& Instance : Active)
	{
		if (Instance.InstanceId == InstanceId)
		{
			return &Instance;
		}
	}
	return nullptr;
}

void FNPSideActivityDirector::ImportCounts(int32 InResolved, int32 InSucceeded, int32 InCollectibles)
{
	ResolvedCount = FMath::Max(0, InResolved);
	SucceededCount = FMath::Max(0, InSucceeded);
	CollectiblesFound = FMath::Max(0, InCollectibles);
}
