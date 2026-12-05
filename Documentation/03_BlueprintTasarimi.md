# Blueprint Tasarım Belgesi

**Durum:** Tasarım. Bu ortamda `.uasset` dosyası üretilemediği için Blueprint'ler henüz oluşturulmadı. Aşağıdaki liste, editörde oluşturulacak Blueprint'leri ve bağlantılarını tanımlar.

## 1. Neden Blueprint gerekiyor

C++ sınıfları bu depoda hazırdır. Blueprint'ler şunlar için gereklidir:

- Kahraman iskeleti, animasyonları ve kostümlerini C++ sınıfına bağlamak.
- Tasarımcı tarafından ayarlanabilir değerleri düzenlemek.
- UI, görev akışları ve sinematik tetikleyicilerini kurmak.

## 2. Oluşturulacak Blueprint'ler

| Blueprint | Ebeveyn sınıf | Tür | Amaç |
| --- | --- | --- | --- |
| `BP_Hero` | `ANPHeroCharacter` | Actor | Kahramanın oynanabilir sınıfı |
| `ABP_Hero` | `UAnimInstance` | Animation Blueprint | Kahraman animasyon mantığı |
| `BP_NPGameMode` | `ANPGameMode` | GameMode | Varsayılan pawn ve denetleyici atamaları |
| `BP_NPPlayerController` | `ANPPlayerController` | PlayerController | Girdi modları, duraklatma |
| `BP_NPHUD` | `AHUD` | HUD | HUD çizimi ve widget yönetimi |
| `WBP_HUD` | `UUserWidget` | Widget | Sağlık, ağ, görev, mini harita, bildirim |
| `WBP_MainMenu` | `UUserWidget` | Widget | Ana menü |
| `WBP_PauseMenu` | `UUserWidget` | Widget | Duraklatma menüsü |
| `WBP_Settings` | `UUserWidget` | Widget | Grafik, ses, girdi ayarları |
| `WBP_SaveSlots` | `UUserWidget` | Widget | Kayıt yuvaları |
| `WBP_Map` | `UUserWidget` | Widget | Şehir haritası |
| `WBP_Costumes`, `WBP_Skills` | `UUserWidget` | Widget | Kostüm ve yetenek ekranları |
| `DA_HeroInput` | `UNPHeroInputConfig` | Data Asset | Girdi eylemleri ve eşleme bağlamı |
| `NS_WebLine` | Niagara System | VFX | Ağın görseli |
| `BP_WebVisual` | `UActorComponent` | Actor Component | `UNPSwingComponent` olaylarını Niagara'ya bağlar |

## 3. `BP_Hero` bağlantıları

**Sınıf ayarları**

- `Mesh` bileşeni: kahraman iskeleti (Skeletal Mesh) atanır. Konum `(0, 0, -96)`, dönüş `(0, -90, 0)` C++ tarafında ayarlıdır.
- `Anim Class`: `ABP_Hero`.
- `Input Config`: `DA_HeroInput` (atanmazsa C++ çalışma zamanında klavye + fare eşlemesi üretir).

**Bileşenler (C++ tarafında oluşturulur, Blueprint'te ayarlanır)**

| Bileşen | Ayarlanacak özellikler |
| --- | --- |
| `CameraBoom` | `TargetArmLength`, `SocketOffset`, `CameraLagSpeed` |
| `FollowCamera` | `FieldOfView` (BaseFieldOfView ile aynı) |
| `SwingComponent` | `Tuning` (bkz. bölüm 4), `AnchorTraceChannel`, `bRequireStaticAnchor`, `RequiredAnchorTag` |

**Olaylar**

- `OnWebAttached(Anchor, RopeLength)` → `BP_WebVisual` ağ çizgisini başlatır.
- `OnWebReleased(bJumpBoost)` → ağ çizgisi biter.

## 4. `SwingComponent.Tuning` için başlangıç değerleri

C++ varsayılanları fiziksel olarak nötrdür. Editörde aşağıdaki aralıklarda ayarlanması önerilir; kesin değerler oynanış testiyle belirlenir.

| Özellik | Varsayılan | Önerilen aralık |
| --- | --- | --- |
| `Gravity` | (0, 0, -980) | Değiştirilmez |
| `QuadraticDrag` | 0.00005 | 0.00003 - 0.00008 |
| `LinearDrag` | 0.015 | 0.0 - 0.05 |
| `MinRopeLength` | 250 | 200 - 400 |
| `MaxRopeLength` | 6500 | 4500 - 8000 |
| `ReelInSpeed` | 1200 | 800 - 1800 |
| `PumpAcceleration` | 1600 | 1000 - 2500 |
| `SteerAcceleration` | 1800 | 1000 - 3000 |
| `ReleaseSpeedScale` | 1.0 | 1.0 (momentum korunur) |
| `ReleaseJumpBoost` | 350 | 0 - 600 |
| `MaxSubstep` | 1/240 | 1/240 - 1/120 |

## 5. `ABP_Hero` animasyon bağlantıları

Animasyon Blueprint'i aşağıdaki C++ değerlerini okur:

| Değişken | Kaynak |
| --- | --- |
| `IsSwinging` | `HeroCharacter->GetSwingComponent()->IsSwinging()` |
| `IsWebTaut` | `IsWebTaut()` |
| `WebDirection` | `GetWebDirection()` |
| `WebTension` | `GetWebTension()` |
| `Speed` | `GetCharacterMovement()->Velocity.Size()` (sallanırken bileşen hızı buraya yazar) |
| `IsFalling` | `GetCharacterMovement()->IsFalling()` |

**Durum makinesi (State Machine):** Idle → Walk/Run → Sprint → Jump → Fall → Land; Swing (gergin / gevşek); WallRun; WallCrawl; Combat.

**Geçiş kuralları:** `IsSwinging` doğruysa Swing durumuna geç. `IsFalling` doğruysa ve `IsSwinging` yanlışsa Fall. Yere inince Land, ardından hıza göre Idle / Walk / Run.

**Blend Space:** Walk ↔ Run ↔ Sprint, `Speed` ile sürülür.

**Not:** Sallanma sırasında karakterin gövde yönü (pitch/roll) ağ yönüne göre `Control Rig` veya animasyon katmanında ayarlanır; C++ yalnızca karakterin yaw açısını hız yönüne çevirir.

## 6. `DA_HeroInput`

| Eylem | Değer türü | Varsayılan tuş (C++ yedeği) |
| --- | --- | --- |
| `MoveAction` | Axis2D | W/A/S/D ve ok tuşları |
| `LookAction` | Axis2D | Fare |
| `JumpAction` | Bool | Space |
| `SwingAction` | Bool | Sağ fare tuşu |
| `SprintAction` | Bool | Sol Shift |
| `WebZipAction` | Bool | Sol Ctrl (Aşama 3) |
| `DodgeAction` | Bool | Sol Alt (Aşama 3) |
| `LightAttackAction` | Bool | Sol fare tuşu (Aşama 3) |
| `HeavyAttackAction` | Bool | Orta fare tuşu / F (Aşama 3) |
| `InteractAction` | Bool | E (Aşama 3) |
| `PauseAction` | Bool | Esc / P |

## 7. UI Blueprint'leri

- `WBP_HUD`: sağlık, ağ göstergesi, görev hedefi, mini harita, Spider-Sense göstergesi, bildirimler, etkileşim ipucu.
- `WBP_MainMenu`: Yeni Oyun, Devam Et, Kayıtlar, Kostümler, Yetenekler, Harita, Görevler, Ayarlar, Çıkış.
- `WBP_Settings`: `UNPSettingsSubsystem` üzerinden `FNPSettings` alanlarını düzenler; her değişiklikte `UpdateSettings` çağrılır.
- `WBP_SaveSlots`: `UNPSaveSubsystem::GetAllSlots()` ile yuvaları listeler; kaydetme, yükleme ve silme.

Her menü düğmesi bir C++ veya Blueprint işlevine bağlanmalıdır. Boş veya tıklanmayan düğme bırakılmaz.

## 8. Doğrulama

Blueprint'ler oluşturulduktan sonra:

1. `Scripts\BuildGame.bat` ile derleme.
2. `BP_Hero` ile Play-In-Editor testi.
3. `Documentation/07_TestPlani.md` içindeki kamera ve hareket senaryoları.
