# Geliştirme Notları

**Tarih:** 2026-12-05
**Dal:** `arena/9ce4a6c4-fps`

## 1. Motor sürümü kararı

- **Hedef: Unreal Engine 5.8** (en güncel kararlı sürüm; 5.8.4 düzeltme sürümü önerilir).
- UE 5.9, bu tarihte yalnızca "MegaJam Preview" olarak yayınlanmıştır (10 Kasım 2026); kararlı sürüm değildir ve üretim için seçilmemiştir.
- Epic, 5.8'i UE5'in son planlanan büyük sürümü olarak duyurmuştur; UE6 erken erişimi 2027 sonu için hedeflenmiştir. Bu nedenle proje UE5 C++/Blueprint modeliyle yazılmıştır.

## 2. Bu turda yapılanlar

1. Çalışma ortamı denetlendi ve erişim raporu yazıldı (`00_ErisimRaporu.md`).
2. Donanım analizi yapıldı (`01_DonanimAnalizi.md`).
3. UE 5.8 proje iskeleti oluşturuldu: `.uproject`, hedef dosyaları, 9 modül, yapılandırma dosyaları.
4. `NightPatrolSim`: ağ sallanma fiziği, bağlantı noktası seçimi, şehir yerleşim üreticisi, görev grafiği, ilerleme, dövüş kuralları, yapay zekâ kuralları, zaman/hava durumu, trafik grafiği.
5. `NightPatrol`: oyun örneği, kayıt sistemi, ayarlar, ortak tipler.
6. `NightPatrolHero`: kahraman, kamera, Enhanced Input, sallanma bileşeni, dövüş bileşeni, hedef bileşeni, dövüş yöneticisi, ilerleme alt sistemi.
7. `NightPatrolWorld`: dünya alt sistemi (şehir, saat, hava durumu, trafik), şehir kurucu, gökyüzü denetleyicisi.
8. `NightPatrolAI`: düşman karakteri, yapay zekâ denetleyicisi, düşman grubu.
9. `NightPatrolMissions`: görev alt sistemi.
10. `NightPatrolAudio`: ses kütüphanesi ve ses alt sistemi.
11. `NightPatrolUI`: tuval HUD'u.
12. `NightPatrolGame`: oyun modu (HUD bağlandı), oyuncu denetleyicisi.
13. Ana bilgisayar testleri yazıldı ve **bu ortamda çalıştırıldı: 123 test, 26156 kontrol, hepsi geçti**.
14. Kurulum, derleme, test, paketleme ve yedekleme betikleri yazıldı.
15. Belgeler, asset manifesti, lisans durumu, test planı ve yedekleme planı yazıldı.
16. GitHub Actions iş akışları `.github/workflows/` yerine `Scripts/CI/` altına kondu (bkz. bölüm 8).

## 3. Doğrulanmamış bölümler

Aşağıdakiler bu ortamda **derlenmedi ve çalıştırılmadı**. İlk derlemede hata çıkması olasıdır; hata metinleri paylaşıldığında düzeltilir.

| Bölüm | Risk |
| --- | --- |
| Tüm UE C++ kodu (dokuz modül) | MSVC + UnrealBuildTool ile derlenmedi |
| UE otomasyon testleri (`NPSimAutomationTests.cpp`) | Çalıştırılmadı |
| PowerShell betikleri | PowerShell bulunmadığı için çalıştırılmadı |
| Batch betikleri | Windows bulunmadığı için çalıştırılmadı |
| GitHub Actions iş akışları | Henüz çalışmadı |

Yazılan UE kodunda simülasyon sınıflarının adları ve imzaları başlık dosyalarına karşı denetlendi; ancak bu, derlemenin geçeceği anlamına gelmez.

## 4. Bilinen sınırlar

1. **İp köşe sarma yok:** Ağ, bağlandığı noktadan kahraman'a düz bir çizgidir. Ara engel veya bina köşesi hesaba katılmaz. Çözüm: ip sarma (rope wrapping) çözücüsü, Aşama 3.
2. **Ağ görseli yok:** `UNPSwingComponent` ağın yalnızca fiziksel ve mantıksal durumunu tutar. Görsel, `OnWebAttached` / `OnWebReleased` olaylarını dinleyen bir Niagara bileşeniyle eklenecektir.
3. **Karakter modeli ve animasyonları yok:** Kahramanın ve düşmanların iskeleti, animasyonları ve animasyon Blueprint'i editörde atanmalıdır. Atanana kadar karakterler oyunda görünmez.
4. **Dövüş animasyonları yok:** Dövüş kuralları ve isabet çözümü çalışır; ancak saldırı evreleri animasyonla eşlenmemiştir.
5. **Şehir geometrisi geçicidir:** `ANPCityBuilder` binaları motor küpüyle çizer. Gerçek bina modelleri, cepheler ve sokak öğeleri Content üretiminde eklenecektir.
6. **Düşmanlar yol bulmaz:** Yapay zekâ denetleyicisi doğrudan yönlendirme kullanır; binaların arasında Navigation System ile yol bulma Aşama 4'te eklenir.
7. **Ses içeriği yok:** `UNPSoundLibrary` boş olduğunda bütün ses çağrıları sessizce geçilir.
8. **HUD tuval ile çizilir:** Türkçe karakterler için kullanılan yazı tipi editörde doğrulanmalıdır. Menüler ve harita henüz yoktur.
9. **Harita yok:** İlk oynanış testi için `Content/Maps/NightPatrol_Main` haritası editörde oluşturulmalıdır (bkz. `README.md`).

## 5. Fizik notları

- Sallanma çözücüsü kararlı ve kare hızından bağımsızdır.
- İp gerginken küçük bir sayısal sönüm vardır (çeyrek salınım başına yaklaşık %0.04 enerji). Alt adım küçültüldükçe azalır; `Swing_IntegrationErrorShrinksWithSubstep` testi bunu doğrular.
- Serbest düşüş ve bırakma sonrası uçuş, sabit ivme için analitik çözümle birebir aynıdır (velocity Verlet).
- Hava direnci kuadratik + doğrusaldır; varsayılan değerlerle terminal hız yaklaşık 44 m/s'dir.

## 6. Şehir üreticisi notları

- Deterministiktir: aynı tohum her zaman aynı şehri üretir.
- Varsayılan yapılandırma: 3.6 km x 3.6 km, 14 bulvar, 46 sokak, 585 yapı adası, **3238 bina**, 7 simge bina, en yüksek bina 539.6 m.
- Bölgeye göre bina sayıları ve yükseklikleri `10_SehirTasarimi.md` içindedir.
- Binaların birbirine ve yollara taşmadığı, parklarda bina olmadığı ve sokak genişliğinin korunduğu testlerle doğrulanmıştır.

## 7. Sıradaki adımlar

1. Kullanıcı: `Scripts\SetupEnvironment.ps1` çıktısını paylaşır.
2. Kullanıcı: `Scripts\GenerateProjectFiles.bat` ve `Scripts\BuildGame.bat` çalıştırır; hata olursa metin paylaşılır.
3. Editörde test haritası oluşturulur (`ANPCityBuilder`, `ANPSkyController`, ışıklar); kahraman oynanır; kamera, sallanma ve dövüş test edilir.
4. Aşama 2: karakter modeli, iskelet, animasyonlar ve animasyon Blueprint'i.
5. Aşama 3: ağ görseli, ip sarma, dövüş animasyonları, düşman görselleri.
6. Aşama 4: gerçek şehir varlıkları, trafik, yayalar, hava durumu görselleri, düşman yol bulma.
7. Aşama 5-9: hikâye akışları, görsel-işitsel kalite, kalite kontrol, teslimat.

## 8. GitHub Actions

Depoya erişen GitHub App'in `workflows` izni yok. GitHub, bu izin olmadan `.github/workflows/` altında dosya oluşturulmasına izin vermez; push reddedilir. Bu nedenle iki iş akışı `Scripts/CI/` altındadır ve etkinleştirme adımları `Scripts/CI/README.md` içinde yazılıdır.
