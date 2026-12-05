# Teknik Mimari

**Durum:** Aşama 2 (oynanış sistemleri yazıldı). Bu belge kodla birlikte güncellenir.
**Doğrulama:** `NightPatrolSim` ana bilgisayarda derlenip test edilir; UE modülleri bu ortamda derlenmemiştir.

## 1. Modüller

Proje dokuz çalışma zamanı modülünden oluşur. Bağımlılıklar tek yönlüdür; döngüsel bağımlılık yoktur.

```
                         NightPatrolGame
        (oyun modu, oyuncu denetleyicisi; bütün özellik modüllerine bağlı)
                 |            |            |            |
        +--------+     +------+-----+  +---+----+  +----+-----+
        |              |            |  |        |  |          |
   NightPatrolUI  NightPatrolAI  NightPatrolMissions  NightPatrolAudio  NightPatrolWorld
        |         /     |              |                  |                 |
        |        /      +--------------+------------------+                 |
        |       /                       |                                    |
        +------+------------------------+------------------------------------+
               |
        NightPatrolHero  (kahraman, sallanma, dövüş, ilerleme)
               |
        NightPatrol      (ortak tipler, GameInstance, kayıt, ayarlar)
               |
        NightPatrolSim   (motordan bağımsız saf C++ simülasyon)
```

| Modül | Sorumluluk | Bağımlılıklar |
| --- | --- | --- |
| `NightPatrolSim` | Sallanma fiziği, bağlantı noktası seçimi, şehir üretimi, görev grafiği, ilerleme, dövüş kuralları, yapay zekâ kuralları, zaman/hava durumu, trafik grafiği. Dünya erişimi ve UObject sahipliği yoktur | Core, CoreUObject |
| `NightPatrol` | Ortak tipler, `UNPGameInstance`, kayıt sistemi, ayarlar | Core, CoreUObject, Engine, InputCore, EnhancedInput, RHI, RenderCore |
| `NightPatrolHero` | Kahraman karakteri, kamera, girdi, sallanma, dövüş, ilerleme alt sistemi | NightPatrol, NightPatrolSim |
| `NightPatrolWorld` | Şehir geometrisi, zaman, hava durumu, trafik verisi, gökyüzü | NightPatrol, NightPatrolSim |
| `NightPatrolAI` | Düşman karakteri, algılama, karar, saldırı, grup doğurma | NightPatrol, NightPatrolSim, NightPatrolHero, NightPatrolMissions, NightPatrolWorld, AIModule, NavigationSystem, GameplayTasks |
| `NightPatrolMissions` | Hikâye görevleri, hedefler, yan etkinlikler | NightPatrol, NightPatrolSim, NightPatrolHero |
| `NightPatrolAudio` | Ses kütüphanesi, olay sesleri, müzik katmanları, ambiyans | NightPatrol, NightPatrolSim |
| `NightPatrolUI` | HUD | NightPatrol, NightPatrolSim, NightPatrolHero, NightPatrolMissions, NightPatrolWorld, Slate, SlateCore, UMG |
| `NightPatrolGame` | Oyun modu, oyuncu denetleyicisi | NightPatrol ve bütün özellik modülleri |

Neden bu yön: Düşmanlar kahramanın hedef bileşenine (`UNPCombatTargetComponent`) ve dövüş yöneticisine (`UNPCombatDirectorSubsystem`) yazar; bu yüzden AI, Hero'ya bağlıdır, Hero AI'ya değil. Görevler ilerleme alt sistemine ödül verir; bu yüzden Missions, Hero'ya bağlıdır. Kahraman modülü görev veya düşman modülüne bağlı olmadığı için kahraman tek başına derlenebilir.

## 2. C++ ve Blueprint görev dağılımı

**C++ (bu depoda):**

- Temel oyun mantığı ve oyun akışı.
- Fizik hesapları (ağ sallanması).
- Dövüş, yapay zekâ, görev, ilerleme, zaman ve hava durumu kuralları.
- Performans açısından kritik sistemler (şehir yerleşim üretimi).
- Veri yönetimi (kayıt, ayarlar).
- Hareket altyapısı (kahraman, kamera, girdi).

**Blueprint (editörde oluşturulacak; tasarımı `03_BlueprintTasarimi.md`):**

- Görev akışları ve etkileşimler (C++ görev alt sistemini yapılandırır).
- UI (menüler, harita; HUD şimdilik C++ tuvaliyle çizilir).
- Sinematik tetikleyicileri.
- Tasarımcı tarafından ayarlanabilir değerler (bileşen özellikleri, veri varlıkları).

Kural: Bir sistem oyun mantığı, fizik veya veri yönetimi içeriyorsa C++ tarafındadır; Blueprint yalnızca bu sınıfları yapılandırır ve birbirine bağlar.

## 3. Önemli tasarım kararları

### 3.1 Simülasyon modülü motordan bağımsızdır

`NightPatrolSim` yalnızca `FVector` ve `FMath` kullanır. Aynı kaynak dosyalar hem UnrealBuildTool hem de `Tests/HostSim` altındaki ana bilgisayar derleyicisi tarafından derlenir. Böylece fizik, şehir üretimi ve bütün oyun kuralları motor olmadan da test edilebilir. Ana bilgisayar testleri `Tests/HostSim/Shim/CoreMinimal.h` içindeki küçük bir API taklidini kullanır; bu taklit oyun derlemesine dahil değildir.

### 3.2 Kayıt sistemi sağlayıcı (provider) modeliyle çalışır

`UNPSaveSubsystem`, `INPSaveDataProvider` arayüzünü uygulayan alt sistemleri kaydeder ve kayıt sırasında her birinden durumunu yazar. Üç sağlayıcı vardır:

| Sağlayıcı | Yazdığı alanlar |
| --- | --- |
| `UNPProgressionSubsystem` | Seviye, XP, yetenek puanı, açık yetenekler, açık kostümler, seçili kostüm, koleksiyon sayısı |
| `UNPMissionSubsystem` | Bölüm, etkin görev, tamamlanan görevler, hedef ilerlemeleri, yan etkinlik sayıları |
| `UNPWorldSubsystem` | Günün saati, hava durumu |

Böylece kayıt sınıfı, görev veya kahraman sistemlerine doğrudan bağımlı olmaz. Yeni bir kalıcı sistem eklendiğinde `UNPSaveGame` içine alan eklenir ve ilgili alt sistem sağlayıcı olarak kaydedilir.

### 3.3 Ayarlar grafik ön ayarlarının tek sahibidir

`UNPSettingsSubsystem`:

- Engine ölçeklenebilirlik gruplarını `SetOverallScalabilityLevel` ile uygular.
- Lumen, Nanite, Virtual Shadow Maps, kenar yumuşatma gibi anahtarları açıkça ayarlar. Bu değerler `ECVF_SetByCode` önceliğiyle yazılır; böylece proje ayarları ve ölçeklenebilirlik grupları (daha düşük öncelik) bunları ezemez. Kullanıcının konsoldan yazdığı komut yine de üstündür.
- Donanım Shader Model 6 desteklemiyorsa gelişmiş özellikleri zorla açmaz.

### 3.4 Modüller arası iletişim

- Alt sistemler (`UGameInstanceSubsystem`, `UTickableWorldSubsystem`) ve dinamik delegeler kullanılır.
- `UNPGameInstance` oyun akışı durumunu tutar ve değişiklikleri yayınlar; UI, ses ve görev sistemleri buna abone olur.
- Dövüş yöneticisi (`UNPCombatDirectorSubsystem`) kahraman modülündedir: hedef kaydı, saldırı jetonları, Spider-Sense tehditleri ve "kahraman fark edildi mi" bilgisi tek yerde toplanır. Düşmanlar buraya yazar, kahraman buradan okur.
- Üst modüller alt modüllere doğrudan başvurmaz; örneğin `NightPatrol`, kahraman modülüne bağımlı değildir.

### 3.5 Hava durumu enum'u iki yerde ayrı tutulur

Çekirdek modülde `ENPWeatherType` (`Core/NPTypes.h`, kayıt alanı `UNPSaveGame::Weather`), simülasyonda `ENPWeatherKind` (`Sim/NPTimeWeather.h`) vardır. İkisi birebir eşlenir (`Cloudy` = `Overcast`). Böylece çekirdek modül simülasyona bağımlı olmaz.

### 3.6 Düşman hareketi

`ANPEnemyAIController` doğrudan yönlendirme kullanır (navmesh gerekmez). Bu ilk sürüm için yeterlidir; binaların arasında yol bulma Aşama 4'te Navigation System ile eklenir.

## 4. Sınıf listesi

### NightPatrolSim

| Sınıf / yapı | Dosya | Açıklama |
| --- | --- | --- |
| `FNPSwingTuning`, `FNPSwingState`, `FNPSwingStepResult`, `FNPSwingSolver` | `Sim/NPSwingSolver.h/.cpp` | İpte sarkaç fiziği: yerçekimi, hava direnci, esnemez ve itmeyen ip, açısal momentum koruyan kısaltma, momentum koruyan bırakma |
| `FNPSwingAnchorSelector` | `Sim/NPSwingAnchor.h/.cpp` | Bağlantı noktası puanlama ve seçimi |
| `FNPCityGenerator`, `FNPCityLayout`, `FNPCityConfig` | `Sim/NPCityLayout.h/.cpp` | Manhattan tarzı şehir yerleşimi üreticisi |
| `FNPMissionTracker`, `FNPSideActivityDirector` | `Sim/NPMissionGraph.h/.cpp` | 31 ana görev, hedefler, yan etkinlik doğurma ve emeklilik |
| `FNPHeroProgression`, `FNPHeroStats` | `Sim/NPProgression.h/.cpp` | XP eğrisi, 23 yetenek, 6 kostüm, kahraman istatistikleri |
| `FNPHeroCombat`, `FNPAttackDef`, `FNPCombatTuning` | `Sim/NPCombatModel.h/.cpp` | 15 saldırı, kombo, kaçınma, Spider-Sense, odak, düşman canı |
| `FNPClock`, `FNPWeatherSystem`, `FNPSkyModel` | `Sim/NPTimeWeather.h/.cpp` | Günün saati, güneş yüksekliği, hava durumu geçişleri, oynanış koşulları |
| `FNPAIDirector`, `FNPAIPerception`, `FNPAttackTokenPool`, `FNPBossModel` | `Sim/NPAIDirector.h/.cpp` | 11 düşman tipi, algılama, karar, saldırı jetonları, 5 boss modeli |
| `FNPTrafficGraph` | `Sim/NPTrafficGraph.h/.cpp` | Yol grafiği, A* rota, şerit konumları |
| `FNPRandom` | `Sim/NPRandom.h` | Deterministik PCG32 rastgele sayı üreteci |

### NightPatrol

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `UNPGameInstance` | `Core/NPGameInstance.h/.cpp` | Alt sistemlere erişim, oyun akışı durumu |
| `UNPSaveGame`, `UNPSaveSlotMeta`, `UNPSettingsSaveGame`, `FNPSaveSlotInfo` | `Core/NPSaveGame.h` | Kayıt veri nesneleri |
| `INPSaveDataProvider` | `Core/NPSaveDataProvider.h` | Kalıcı durum sağlayıcı arayüzü |
| `UNPSaveSubsystem` | `Core/NPSaveSubsystem.h/.cpp` | Çoklu yuva, otomatik kayıt, yuva üst verisi |
| `UNPSettingsSubsystem` | `Core/NPSettingsSubsystem.h/.cpp` | Grafik, ekran, girdi ve ses ayarları |
| `FNPSettings` ve ortak enum'lar | `Core/NPTypes.h` | Paylaşılan tipler |

### NightPatrolHero

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `ANPHeroCharacter` | `NPHeroCharacter.h/.cpp` | Üçüncü şahıs karakter, kamera, Enhanced Input, dövüş ve sallanma girdisi |
| `UNPSwingComponent` | `NPSwingComponent.h/.cpp` | Bağlantı noktası arama, fizik, çarpışmalı hareket |
| `UNPCombatComponent` | `NPCombatComponent.h/.cpp` | Saldırı zincirleri, isabet çözümü, kaçınma, Spider-Sense, ağır çekim |
| `UNPCombatTargetComponent` | `NPCombatTargetComponent.h/.cpp` | Düşman canı, sersemletme, yenilgi olayları |
| `UNPCombatDirectorSubsystem` | `NPCombatDirector.h/.cpp` | Hedef kaydı, saldırı jetonları, tehdit listesi, farkındalık |
| `UNPProgressionSubsystem` | `NPProgressionSubsystem.h/.cpp` | XP, seviye, yetenek, kostüm; kayıt sağlayıcısı |
| `UNPHeroInputConfig` | `NPHeroInputConfig.h` | Editörde hazırlanan girdi varlıkları için veri varlığı |

### NightPatrolWorld

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `UNPWorldSubsystem` | `NPWorldSubsystem.h/.cpp` | Şehir yerleşimi, trafik grafiği, saat, hava durumu, oynanış koşulları; kayıt sağlayıcısı |
| `ANPCityBuilder` | `NPCityBuilder.h/.cpp` | Yerleşimden örneklenmiş (instanced) küplerle şehir geometrisi |
| `ANPSkyController` | `NPSkyController.h/.cpp` | Güneş, gökyüzü ışığı ve sisi saat ve hava durumundan sürer |

### NightPatrolAI

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `ANPEnemyCharacter` | `NPEnemyCharacter.h/.cpp` | Düşman tipi, can, yenilgi olayı, görev bildirimi |
| `ANPEnemyAIController` | `NPEnemyAIController.h/.cpp` | Algılama, farkındalık, karar, hareket, saldırı |
| `ANPEnemySpawnGroup` | `NPEnemySpawnGroup.h/.cpp` | Bir grup düşmanı doğurur |

### NightPatrolMissions

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `UNPMissionSubsystem` | `NPMissionSubsystem.h/.cpp` | Görev başlatma, hedef ilerlemesi, ödül, yan etkinlikler; kayıt sağlayıcısı |

### NightPatrolAudio

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `UNPSoundLibrary` | `NPSoundLibrary.h` | Olay sesleri, müzik katmanları, ambiyans döngüleri (veri varlığı) |
| `UNPAudioSubsystem` | `NPAudioSubsystem.h/.cpp` | Olay sesi çalma, müzik durumu, ambiyans; kütüphane yoksa sessiz çalışır |

### NightPatrolUI

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `ANPHUD` | `NPHUD.h/.cpp` | Tuval (canvas) ile can, odak, kombo, Spider-Sense uyarısı, görev listesi, saat |

### NightPatrolGame

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `ANPGameMode` | `NPGameMode.h/.cpp` | Varsayılan pawn, denetleyici ve HUD; oyun akışını başlatır |
| `ANPPlayerController` | `NPPlayerController.h/.cpp` | Oyun ve menü girdi modları |

## 5. Ağ sallanma sistemi (fizik modeli)

- Kahraman bir nokta kütledir. Kuvvetler: yerçekimi, doğrusal ve kuadratik hava direnci, oyuncu girdisi ivmesi.
- Ağ, eşitsizlik biçiminde bir mesafe kısıtıdır: `|P - Bağlantı| <= İpUzunluğu`. Kahraman kürenin dışına çıkacaksa konum geri izdüşürülür ve dışa doğru radyal hız bileşeni silinir.
- İp itmez: gerilim sıfırın altına düşerse ip gevşer.
- İp kısaltılırken bağlantı noktasına göre açısal momentum korunur (`v_t * L = sabit`).
- Bırakıldığında hız aynen korunur (yalnızca ayarlandıysa küçük bir sıçrama ivmesi eklenir).
- Entegrasyon: sabit alt adımlarla velocity Verlet + konum tabanlı ip izdüşümü. Kararlıdır ve kare hızından bağımsızdır (30, 60, 144 FPS'te aynı hareket). İp gerginken hafif sönümlüdür (varsayılan alt adımda çeyrek salınım başına yaklaşık %0.04 enerji); bu, fiziksel hava direncinden iki mertebe küçüktür.

Çarpışma: her adımda kapsül süpürme (sweep) ile hareket ettirilir, engelde yüzey boyunca kaydırılır ve çözücü durumu gerçek harekete göre düzeltilir. Yürünebilir zemine değildiğinde sallanma sona erer.

## 6. Dövüş akışı

1. Girdi `UNPCombatComponent::TryLightAttack` / `TryHeavyAttack` / `TryWebShot` / `TryFinisher` / `TryDodge` çağırır.
2. `FNPHeroCombat::StartAttack` saldırıyı başlatır; aynı zincirin sonraki saldırısı toparlanma evresinde veya kısa bir süre sonra seçilir.
3. Etkin evrede menzil ve yay içindeki hedefler (`UNPCombatTargetComponent`) bir kez vurulur; menzilli saldırı nişan yönüne en yakın tek hedefi vurur. Her isabet `FNPHeroCombat::RegisterHit` ile bir kez kaydedilir (kombo, odak, bitirici iyileşmesi).
4. Düşman saldırısı başlamadan önce `UNPCombatDirectorSubsystem::ReportIncomingAttack` ile duyurulur; kahramanın Spider-Sense'i buradan okur. Saldırı jetonu olmayan düşman saldıramaz.
5. Kusursuz kaçınma ağır çekimi başlatır; süre bitince normal hıza dönülür.

## 7. Bir sistem değiştirildiğinde

- `NightPatrolSim` değişirse: `Tests/HostSim/run_host_tests.sh` çalıştırılır; UE tarafında sarmalayıcılar (`UNPSwingComponent`, `UNPCombatComponent`, `ANPEnemyAIController`, alt sistemler) etkilenir.
- `NightPatrol` değişirse: bütün üst modüller etkilenir; arayüzler geriye dönük uyumlu tutulur.
- Kayıt alanı eklenirse: `UNPSaveGame` içine alan eklenir, `SaveVersion` artırılır ve geçiş (migration) kodu `NPSaveGame.cpp` içine yazılır.
