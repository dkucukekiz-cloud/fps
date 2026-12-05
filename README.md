# Night Patrol

**Görünen ad:** Spider-Man: Gece Devriyesi
**Motor:** Unreal Engine 5.8 (C++ ve Blueprint)
**Platform:** Windows PC
**Tür:** Açık dünya, aksiyon, macera, süper kahraman

> **Durum: Aşama 2 (oynanış sistemleri yazıldı). Bu proje tamamlanmış bir oyun değildir.**
> Kaynak kod, yapılandırma, betikler ve belgeler hazırdır. Henüz karakter modeli, animasyon, harita, ses, müzik ve diğer varlıklar yoktur. Oyun bu haliyle derlenip oynanamaz; ilk oynanabilir sürüm için aşağıdaki adımların uygulanması gerekir.

## 1. Şu anda ne var

| Var | Yok |
| --- | --- |
| UE 5.8 proje yapısı ve 9 C++ modülü | Derlenmiş oyun veya `.exe` |
| Ağ sallanma fiziği (test edilmiş) | Ağın görseli |
| Bağlantı noktası seçimi (test edilmiş) | İp köşe sarma |
| Şehir yerleşim üreticisi (test edilmiş, 3238 bina) | Gerçek bina modelleri ve sokak öğeleri |
| Şehir kurucu ve gökyüzü denetleyicisi (derlenmedi) | Şehrin ışıklandırılması, hava durumu görselleri |
| Kayıt sistemi, ayarlar, oyun akışı | Harita (`.umap`) ve Blueprint'ler |
| Kahraman sınıfı, kamera, girdi | Karakter modeli, iskelet, animasyonlar |
| Dövüş kuralları, Spider-Sense, ağır çekim (test edilmiş) | Dövüş animasyonları, düşman görselleri |
| Görevler, ilerleme, düşman AI, zaman/hava durumu, trafik (test edilmiş) | Görev akışları, yol bulma, trafik ve yaya varlıkları |
| Dünya, görev, AI, ses ve HUD modülleri (derlenmedi) | Ses ve müzik içeriği, menüler, harita |
| Kurulum, derleme, test, paketleme, yedekleme betikleri | Betiklerin ve iş akışlarının çalıştırılması |
| 123 ana bilgisayar testi (hepsi geçti) | UE otomasyon testlerinin çalıştırılması |

Ayrıntılı durum: `Documentation/Raporlar/GelistirmeRaporu_2026-12-05.md`

## 2. Gereksinimler

- Windows 10/11 64-bit
- Unreal Engine 5.8 (Epic Games Launcher üzerinden; 5.8.4 önerilir)
- Visual Studio 2022, "Desktop development with C++" bileşenleri
- Git ve Git LFS
- Önerilen donanım: 8+ çekirdek CPU, 32 GB RAM, DirectX 12 destekli 8 GB+ VRAM ekran kartı, NVMe SSD

## 3. Kurulum ve ilk derleme

```powershell
# 1) Depoyu klonlayin (Git LFS kuruluysa varliklar da iner)
git clone https://github.com/dkucukekiz-cloud/fps.git
cd fps
git lfs install

# 2) Ortami denetleyin (salt okunur; hicbir sey kurmaz)
powershell -ExecutionPolicy Bypass -File .\Scripts\SetupEnvironment.ps1

# 3) Proje dosyalarini uretin
.\Scripts\GenerateProjectFiles.bat

# 4) Editör hedefini derleyin
.\Scripts\BuildGame.bat Editor Development

# 5) Editörü açin
.\Scripts\RunEditor.bat
```

Betikler motoru `NP_ENGINE_ROOT` ortam değişkeninden veya varsayılan `C:\Program Files\Epic Games\UE_5.8` yolundan bulur.

**Derleme hatası alırsanız** `Logs\` klasöründeki ilgili günlük dosyasını paylaşın. Kod bu ortamda MSVC ile derlenemediği için ilk derlemede hata çıkması olasıdır.

## 4. Editörde yapılacak ilk işlemler

Derleme başarılı olduktan sonra:

1. **Harita:** `File > New Level > Basic` ile bir geliştirme haritası oluşturun ve `/Game/Maps/NightPatrol_Main` olarak kaydedin. Bu harita zemin ve bir PlayerStart içerir; geçici bir test alanıdır, nihai dünya değildir.
2. **Şehir:** Haritaya bir `ANPCityBuilder` aktörü ekleyin; Play sırasında binaları üretir. İsteğe bağlı olarak bir `ANPSkyController` ekleyin (güneş ışığı, gökyüzü ışığı ve sis).
3. **Oynanış:** Play düğmesine basın. Kahraman zeminde yürüyebilir, koşabilir ve zıplayabilir. Sağ fare tuşuyla ağ atılır; binalar varsa sallanma başlar. Dövüş için haritaya bir `ANPEnemySpawnGroup` ekleyin.
4. **Kahraman modeli:** `BP_Hero` Blueprint'ini oluşturup `ANPHeroCharacter` sınıfından türetin ve iskeleti atayın (`Documentation/03_BlueprintTasarimi.md`).
5. **Kalıcı harita:** `Project Settings > Maps & Modes` içinde başlangıç haritasını ayarlayın.

## 5. Kontroller (varsayılan)

| Tuş | İşlev |
| --- | --- |
| W / A / S / D | Hareket |
| Fare | Kamera |
| Space | Zıplama; sallanırken ağdan sıçrayarak bırakma |
| Sağ fare tuşu (basılı) | Ağ at ve sallan; bırakınca ağdan çık |
| Sol Shift | Sprint; sallanırken ağı kısalt |
| Sol fare tuşu | Hafif saldırı zinciri; havada hava saldırısı |
| E | Ağır saldırı zinciri |
| Q | Ağ atışı |
| F | Bitirici (tam odak gerekir) |
| Sol Ctrl | Kaçınma |

## 6. Testler

```bash
# Motor gerektirmeyen simülasyon testleri (C++20 derleyici yeterli)
bash Tests/HostSim/run_host_tests.sh
```

```powershell
# UE otomasyon testleri (derlemeden sonra)
.\Scripts\RunTests.bat
```

## 7. Paketleme

```powershell
.\Scripts\PackageWindows.bat
```

Çıktı `Saved\Packaged\Windows` klasörüne yazılır. Paketleme, harita ve varlıklar eklendikten sonra anlamlıdır.

## 8. Dizin yapısı

| Yol | İçerik |
| --- | --- |
| `NightPatrol.uproject` | Proje dosyası |
| `Source/` | C++ kaynakları (9 modül) |
| `Config/` | Yapılandırma |
| `Content/` | UE varlıkları (şu anda boş) |
| `Plugins/` | Proje eklentileri (şu anda boş) |
| `Build/` | Paketleme kaynakları |
| `Scripts/` | Kurulum, derleme, test, paketleme, yedekleme betikleri |
| `Documentation/` | Belgeler ve raporlar |
| `Tests/` | Ana bilgisayar testleri |
| `Scripts/CI/` | GitHub Actions iş akışları (`.github/workflows/` izni gerektiği için burada bekliyor) |

## 9. Belgeler

| Belge | İçerik |
| --- | --- |
| `Documentation/00_ErisimRaporu.md` | Ölçülen erişim durumu |
| `Documentation/01_DonanimAnalizi.md` | Donanım uygunluk analizi |
| `Documentation/02_Mimari.md` | Modüller, sınıflar, tasarım kararları |
| `Documentation/03_BlueprintTasarimi.md` | Oluşturulacak Blueprint'ler ve bağlantıları |
| `Documentation/04_AssetManifest.md` | İhtiyaç duyulan varlıklar |
| `Documentation/05_LisansVeFikriMulkiyet.md` | Lisans ve fikrî mülkiyet durumu |
| `Documentation/06_GelistirmeNotlari.md` | Kararlar, sınırlar, sıradaki adımlar |
| `Documentation/07_TestPlani.md` | Test planı ve sonuçları |
| `Documentation/08_YedeklemePlani.md` | Git, LFS ve yedekleme |
| `Documentation/09_HikayeVeGorevler.md` | Hikâye, 31 görev, boss tasarımları |
| `Documentation/10_SehirTasarimi.md` | Şehir tasarımı ve ölçüleri |
| `Documentation/Raporlar/` | Geliştirme raporları |

## 10. Fikrî mülkiyet uyarısı

Spider-Man adı, karakteri ve ilgili karakterler Marvel'e aittir; oyun hakları Sony Interactive Entertainment kapsamındadır. Ticari veya halka açık bir sürüm için lisans gerekir. Proje, lisans alınana kadar özgün bir örümcek temalı kahraman oyunu olarak geliştirilmektedir. Ayrıntılar: `Documentation/05_LisansVeFikriMulkiyet.md`.
