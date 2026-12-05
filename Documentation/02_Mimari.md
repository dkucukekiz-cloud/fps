# Teknik Mimari

**Durum:** Aşama 1 (altyapı). Bu belge kodla birlikte güncellenir.

## 1. Modüller

Proje dokuz çalışma zamanı modülünden oluşur. Bağımlılıklar tek yönlüdür; döngüsel bağımlılık yoktur.

```
                    NightPatrolGame            (oyun modu, oyuncu denetleyicisi)
                          |
        +-----------------+-----------------+
        |                                   |
   NightPatrolHero                    NightPatrolUI / Missions / Audio / World / AI
        |                                   |
        +-----------------+-----------------+
                          |
                     NightPatrol              (ortak tipler, GameInstance, kayıt, ayarlar)
                          |
                    NightPatrolSim             (motordan bağımsız saf C++ simülasyon)
```

| Modül | Sorumluluk | Bağımlılıklar |
| --- | --- | --- |
| `NightPatrolSim` | Ağ sallanma fiziği, bağlantı noktası seçimi, şehir yerleşim üreticisi. Dünya erişimi ve UObject sahipliği yoktur | Core, CoreUObject |
| `NightPatrol` | Ortak tipler, `UNPGameInstance`, kayıt sistemi, ayarlar | Core, CoreUObject, Engine, InputCore, EnhancedInput, RHI, RenderCore |
| `NightPatrolHero` | Kahraman karakteri, kamera, girdi, ağ sallanma bileşeni | NightPatrol, NightPatrolSim |
| `NightPatrolWorld` | Şehir üretimi, gün/gece, hava durumu, trafik, yayalar | NightPatrol, NightPatrolSim |
| `NightPatrolAI` | Düşmanlar, algılama, davranış ağaçları, takım koordinasyonu | NightPatrol, NightPatrolSim, AIModule, NavigationSystem, GameplayTasks |
| `NightPatrolMissions` | Hikâye, görevler, hedefler, yan etkinlikler, boss akışları | NightPatrol |
| `NightPatrolAudio` | Dinamik müzik, ambiyans, ses efektleri | NightPatrol |
| `NightPatrolUI` | HUD, menüler, harita | NightPatrol, Slate, SlateCore, UMG |
| `NightPatrolGame` | Oyun modu, oyuncu denetleyicisi | NightPatrol, NightPatrolHero |

## 2. C++ ve Blueprint görev dağılımı

**C++ (bu depoda):**

- Temel oyun mantığı ve oyun akışı.
- Fizik hesapları (ağ sallanması).
- Performans açısından kritik sistemler (şehir yerleşim üretimi).
- Veri yönetimi (kayıt, ayarlar).
- Hareket altyapısı (kahraman, kamera, girdi).

**Blueprint (editörde oluşturulacak; tasarımı `03_BlueprintTasarimi.md`):**

- Görev akışları ve etkileşimler.
- UI (HUD, menüler, harita).
- Sinematik tetikleyicileri.
- Tasarımcı tarafından ayarlanabilir değerler (bileşen özellikleri, veri varlıkları).

Kural: Bir sistem oyun mantığı, fizik veya veri yönetimi içeriyorsa C++ tarafındadır; Blueprint yalnızca bu sınıfları yapılandırır ve birbirine bağlar.

## 3. Önemli tasarım kararları

### 3.1 Simülasyon modülü motordan bağımsızdır

`NightPatrolSim` yalnızca `FVector` ve `FMath` kullanır. Aynı kaynak dosyalar hem UnrealBuildTool hem de `Tests/HostSim` altındaki ana bilgisayar derleyicisi tarafından derlenir. Böylece fizik ve şehir üretimi, motor olmadan da test edilebilir. Ana bilgisayar testleri `Tests/HostSim/Shim/CoreMinimal.h` içindeki küçük bir API taklidini kullanır; bu taklit oyun derlemesine dahil değildir.

### 3.2 Kayıt sistemi sağlayıcı (provider) modeliyle çalışır

`UNPSaveSubsystem`, `INPSaveDataProvider` arayüzünü uygulayan alt sistemleri kaydeder ve kayıt sırasında her birinden durumunu yazar. Böylece kayıt sınıfı, görev veya kahraman sistemlerine doğrudan bağımlı olmaz. Yeni bir kalıcı sistem eklendiğinde `UNPSaveGame` içine alan eklenir ve ilgili alt sistem sağlayıcı olarak kaydedilir.

### 3.3 Ayarlar grafik ön ayarlarının tek sahibidir

`UNPSettingsSubsystem`:

- Engine ölçeklenebilirlik gruplarını `SetOverallScalabilityLevel` ile uygular.
- Lumen, Nanite, Virtual Shadow Maps, kenar yumuşatma gibi anahtarları açıkça ayarlar. Bu değerler `ECVF_SetByCode` önceliğiyle yazılır; böylece proje ayarları ve ölçeklenebilirlik grupları (daha düşük öncelik) bunları ezemez. Kullanıcının konsoldan yazdığı komut yine de üstündür.
- Donanım Shader Model 6 desteklemiyorsa gelişmiş özellikleri zorla açmaz.

### 3.4 Modüller arası iletişim

- Alt sistemler (`UGameInstanceSubsystem`) ve dinamik delegeler kullanılır.
- `UNPGameInstance` oyun akışı durumunu tutar ve değişiklikleri yayınlar; UI, ses ve görev sistemleri buna abone olur.
- Üst modüller alt modüllere doğrudan başvurmaz; örneğin `NightPatrol`, kahraman modülüne bağımlı değildir.

## 4. Sınıf listesi (bu turda oluşturulanlar)

### NightPatrolSim

| Sınıf / yapı | Dosya | Açıklama |
| --- | --- | --- |
| `FNPSwingTuning` | `Sim/NPSwingSolver.h` | Sallanma fiziği ayar parametreleri (USTRUCT) |
| `FNPSwingState`, `FNPSwingStepResult` | `Sim/NPSwingSolver.h` | Simülasyon durumu ve adım sonucu |
| `FNPSwingSolver` | `Sim/NPSwingSolver.h/.cpp` | İpte sarkaç fiziği: yerçekimi, hava direnci, esnemez ve itmeyen ip, açısal momentum koruyan kısaltma, momentum koruyan bırakma |
| `FNPSwingAnchorSelector` | `Sim/NPSwingAnchor.h/.cpp` | Bağlantı noktası puanlama ve seçimi |
| `FNPCityGenerator`, `FNPCityLayout`, `FNPCityConfig` | `Sim/NPCityLayout.h/.cpp` | Manhattan tarzı şehir yerleşimi üreticisi |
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
| `ANPHeroCharacter` | `NPHeroCharacter.h/.cpp` | Üçüncü şahıs karakter, kamera, Enhanced Input |
| `UNPSwingComponent` | `NPSwingComponent.h/.cpp` | Bağlantı noktası arama, fizik, çarpışmalı hareket |
| `UNPHeroInputConfig` | `NPHeroInputConfig.h` | Editörde hazırlanan girdi varlıkları için veri varlığı |

### NightPatrolGame

| Sınıf | Dosya | Açıklama |
| --- | --- | --- |
| `ANPGameMode` | `NPGameMode.h/.cpp` | Varsayılan pawn ve denetleyici, oyun akışını başlatır |
| `ANPPlayerController` | `NPPlayerController.h/.cpp` | Oyun ve menü girdi modları |

## 5. Ağ sallanma sistemi (fizik modeli)

- Kahraman bir nokta kütledir. Kuvvetler: yerçekimi, doğrusal ve kuadratik hava direnci, oyuncu girdisi ivmesi.
- Ağ, eşitsizlik biçiminde bir mesafe kısıtıdır: `|P - Bağlantı| <= İpUzunluğu`. Kahraman kürenin dışına çıkacaksa konum geri izdüşürülür ve dışa doğru radyal hız bileşeni silinir.
- İp itmez: gerilim sıfırın altına düşerse ip gevşer.
- İp kısaltılırken bağlantı noktasına göre açısal momentum korunur (`v_t * L = sabit`).
- Bırakıldığında hız aynen korunur (yalnızca ayarlandıysa küçük bir sıçrama ivmesi eklenir).
- Entegrasyon: sabit alt adımlarla velocity Verlet + konum tabanlı ip izdüşümü. Kararlıdır ve kare hızından bağımsızdır (30, 60, 144 FPS'te aynı hareket). İp gerginken hafif sönümlüdür (varsayılan alt adımda çeyrek salınım başına yaklaşık %0.04 enerji); bu, fiziksel hava direncinden iki mertebe küçüktür.

Çarpışma: her adımda kapsül süpürme (sweep) ile hareket ettirilir, engelde yüzey boyunca kaydırılır ve çözücü durumu gerçek harekete göre düzeltilir. Yürünebilir zemine değildiğinde sallanma sona erer.

## 6. Bir sistem değiştirildiğinde

- `NightPatrolSim` değişirse: `Tests/HostSim/run_host_tests.sh` çalıştırılır; UE tarafında yalnızca `NPSwingComponent` ve `NightPatrolWorld` etkilenir.
- `NightPatrol` değişirse: bütün üst modüller etkilenir; arayüzler geriye dönük uyumlu tutulur.
- Kayıt alanı eklenirse: `UNPSaveGame` içine alan eklenir, `SaveVersion` artırılır ve geçiş (migration) kodu `NPSaveGame.cpp` içine yazılır.
