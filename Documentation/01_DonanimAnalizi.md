# Donanım ve Performans Uygunluk Analizi

**Tarih:** 2026-12-05

Kaynak: Epic Games resmî belgesi, *Hardware and Software Specifications for Unreal Engine*
(https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine)
ve *Virtual Shadow Maps* / *Lumen Technical Details* sayfaları. Sayfalar bu tarihte okunmuştur; Epic içerikleri değiştirebilir.

## 1. Epic'in resmî gereksinimleri (özet)

| Konu | Gereksinim |
| --- | --- |
| Motoru çalıştırma | Windows 10 sürüm 22H2 (64-bit) veya Windows 10 Enterprise 21H2 (64-bit); DirectX End-User Runtimes (Haziran 2010) |
| Önerilen geliştirme sistemi | Windows 11; dört çekirdekli Intel veya AMD, 2.5 GHz veya daha hızlı; 32 GB RAM; 8 GB veya daha fazla VRAM; DirectX 12 uyumlu ekran kartı |
| Epic'in kendi geliştirme iş istasyonu | AMD Ryzen Threadripper PRO 7985WX, 256 GB DDR5 RAM, NVIDIA RTX 4080 16 GB, 1400 W güç kaynağı |
| Yerel derleme | Dağıtık derleme yoksa 12-16 çekirdek pratik taban çizgisidir |
| Lumen GI, Lumen Reflections, MegaLights | DirectX 12, Shader Model 6 etkin; NVIDIA RTX 2000 serisi veya daha yeni, AMD RX 6000 serisi veya daha yeni, Intel Arc A serisi veya daha yeni |
| Nanite ve Virtual Shadow Maps | DirectX 12 (Shader Model 6.6 atomikleri) veya Vulkan; Shader Model 6 etkin; güncel sürücüler |
| Lumen donanım ışın izleme | Shader Model 6 ve ışın izleme destekli DX12 ekran kartı |

## 2. Bu çalışma ortamının ölçülen kapasitesi

| Bileşen | Ölçüm | Epic gereksinimine göre durum |
| --- | --- | --- |
| İşletim sistemi | Debian GNU/Linux 12 | Windows 10/11 değil. UE5'in Linux sürümü kaynak koddan derleme gerektirir |
| CPU | 2 vCPU, Xeon 2.60 GHz | Yetersiz (en az 4 çekirdek; derleme için 12-16) |
| RAM | 3.8 GiB | Yetersiz (32 GB önerilir) |
| GPU | Yok | Yetersiz (DX12 ekran kartı zorunlu) |
| VRAM | Yok | Yetersiz (8 GB+) |
| Disk | 20 GB boş | Yetersiz (motor tek başına yaklaşık 100 GB) |
| DirectX | Yok (Linux) | Yetersiz |

**Sonuç:** Bu ortamda Unreal Engine 5 kurulamaz ve çalıştırılamaz. Motoru zorla çalıştırmak için hiçbir girişimde bulunulmamıştır. Bu nedenle proje, kullanıcının Windows bilgisayarında derlenip çalıştırılacak şekilde hazırlanmıştır.

## 3. Kullanıcının bilgisayarı için gerekenler

| Bileşen | En düşük (çalıştırma) | Önerilen (bu proje için) |
| --- | --- | --- |
| İşletim sistemi | Windows 10 64-bit (22H2) | Windows 11 64-bit |
| CPU | 4 çekirdek, 2.5 GHz | 8+ çekirdek (derleme süresi için 12-16) |
| RAM | 16 GB | 32 GB veya daha fazla |
| GPU | DX12 uyumlu, 6-8 GB VRAM | RTX 3060 / RX 6700 XT veya üzeri, 8 GB+ VRAM |
| Depolama | 100 GB boş alan | NVMe SSD, 300 GB+ boş alan |
| DirectX | DirectX 12 | DirectX 12, Shader Model 6 |

Bu projenin hedefi gece aydınlatması, Lumen, Nanite ve Virtual Shadow Maps kullanan büyük bir açık dünya olduğundan, "önerilen" sütunu gerçekçi alt sınırdır.

## 4. Bilgisayar yetersizse ne yapılmalı

1. `Scripts\SetupEnvironment.ps1` çıktısına göre eksik bileşen belirlenir.
2. **Oyun daha düşük özellikli bilgisayarlarda açılabilecek şekilde yapılandırılmıştır:** `UNPSettingsSubsystem` donanım Shader Model 6 desteklemiyorsa Lumen, Nanite ve Virtual Shadow Maps'i zorla açmaz ve Low ön ayarına düşer.
3. Low / Medium / High / Ultra / Custom ön ayarları çalışma zamanında değiştirilebilir.
4. Geliştirme için alternatif ortam: uzak masaüstü veya bulut tabanlı Windows makinesi (GPU ve depolama gereksinimleri yukarıdaki tablodadır). Ücretli hizmet kullanıcı onayı olmadan başlatılmaz.

## 5. Hedef performans

Hedef kare hızı donanıma göre belirlenir; desteklenmeyen bir FPS veya grafik kalitesi vaat edilmez. Performans ölçümleri ancak oyun kullanıcının bilgisayarında çalıştığında yapılabilir ve `Documentation/07_TestPlani.md` içindeki tabloda kaydedilir.
