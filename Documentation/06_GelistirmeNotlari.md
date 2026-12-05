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
4. `NightPatrolSim`: ağ sallanma fiziği, bağlantı noktası seçimi, şehir yerleşim üreticisi.
5. `NightPatrol`: oyun örneği, kayıt sistemi, ayarlar, ortak tipler.
6. `NightPatrolHero`: kahraman, kamera, Enhanced Input, sallanma bileşeni.
7. `NightPatrolGame`: oyun modu, oyuncu denetleyicisi.
8. Ana bilgisayar testleri yazıldı ve **bu ortamda çalıştırıldı: 29 test, 105 kontrol, hepsi geçti**.
9. Kurulum, derleme, test, paketleme ve yedekleme betikleri yazıldı.
10. Belgeler, asset manifesti, lisans durumu, test planı ve yedekleme planı yazıldı.

## 3. Doğrulanmamış bölümler

Aşağıdakiler bu ortamda **derlenmedi ve çalıştırılmadı**. İlk derlemede hata çıkması olasıdır; hata metinleri paylaşıldığında düzeltilir.

| Bölüm | Risk |
| --- | --- |
| Tüm UE C++ kodu | MSVC + UnrealBuildTool ile derlenmedi |
| UE otomasyon testleri (`NPSimAutomationTests.cpp`) | Çalıştırılmadı |
| PowerShell betikleri | PowerShell bulunmadığı için çalıştırılmadı |
| Batch betikleri | Windows bulunmadığı için çalıştırılmadı |
| GitHub Actions iş akışları | Henüz çalışmadı |

## 4. Bilinen sınırlar

1. **İp köşe sarma yok:** Ağ, bağlandığı noktadan kahraman'a düz bir çizgidir. Ara engel veya bina köşesi hesaba katılmaz. Çözüm: ip sarma (rope wrapping) çözücüsü, Aşama 3.
2. **Ağ görseli yok:** `UNPSwingComponent` ağın yalnızca fiziksel ve mantıksal durumunu tutar. Görsel, `OnWebAttached` / `OnWebReleased` olaylarını dinleyen bir Niagara bileşeniyle eklenecektir.
3. **Karakter modeli ve animasyonları yok:** Kahramanın iskeleti, animasyonları ve animasyon Blueprint'i editörde atanmalıdır. Atanana kadar kahraman oyunda görünmez.
4. **Duvar hareketleri, dövüş ve Spider-Sense henüz yok:** Aşama 3.
5. **Şehir henüz dünyaya yerleştirilmedi:** Yerleşim verisi üretiliyor; binaların sahneye aktarılması Aşama 4.
6. **Harita yok:** İlk oynanış testi için `Content/Maps/NightPatrol_Main` haritası editörde oluşturulmalıdır (bkz. `README.md`).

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
3. Editörde test haritası oluşturulur ve kahraman oynanır; kamera ve sallanma test edilir.
4. Aşama 2: karakter modeli, iskelet, animasyonlar ve animasyon Blueprint'i.
5. Aşama 3: duvar hareketleri, dövüş, Spider-Sense, ağ görseli, ip sarma.
6. Aşama 4: şehrin sahneye aktarılması, trafik, yayalar, hava durumu, gün/gece.
7. Aşama 5-9: hikâye, ilerleme, görsel-işitsel kalite, kalite kontrol, teslimat.
