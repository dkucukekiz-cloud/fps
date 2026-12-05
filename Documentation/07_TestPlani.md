# Test Planı ve Durumu

**Tarih:** 2026-12-05

## 1. Durum özeti

| Test kategorisi | Durum | Bulunan hata | Düzeltme |
| --- | --- | --- | --- |
| C++ ve Blueprint (UE derlemesi) | NOT TESTED | - | UE derlemesi yapılmadı |
| Kamera | NOT TESTED | - | Oyun çalıştırılmadı |
| Karakter hareketi | NOT TESTED | - | Oyun çalıştırılmadı |
| Ağ fiziği (bağımsız çözücü) | PASSED | 5 test başarısızdı, düzeltildi | Bkz. bölüm 2 |
| Ağ fiziği (oyun içi) | NOT TESTED | - | Oyun çalıştırılmadı |
| Animasyonlar | NOT TESTED | - | Varlıklar yok |
| Dövüş kuralları (bağımsız model) | PASSED | 0 | Bkz. bölüm 2 |
| Dövüş (oyun içi) | NOT TESTED | - | Oyun çalıştırılmadı |
| Düşman AI kuralları (bağımsız model) | PASSED | 2 test başarısızdı, düzeltildi | Bkz. bölüm 2 |
| Düşman AI (oyun içi) | NOT TESTED | - | Oyun çalıştırılmadı |
| Görevler ve ilerleme (bağımsız model) | PASSED | 6 test başarısızdı, düzeltildi | Bkz. bölüm 2 |
| Açık dünya (yerleşim verisi) | PASSED | - | Bkz. bölüm 2 |
| Açık dünya (sahne) | NOT TESTED | - | Sahne kurulmadı |
| Zaman, hava durumu, trafik grafiği | PASSED | 1 test başarısızdı, düzeltildi | Bkz. bölüm 2 |
| Görevler (oyun içi) | NOT TESTED | - | Oyun çalıştırılmadı |
| Boss savaşları | NOT TESTED | - | Oyun çalıştırılmadı |
| Ses ve müzik | NOT TESTED | - | Varlıklar yok |
| Menü ve UI | NOT TESTED | - | HUD kodu yazıldı, oyun çalıştırılmadı |
| Kayıt sistemi | NOT TESTED | - | UE derlemesi yapılmadı |
| Performans | NOT TESTED | - | Oyun çalıştırılmadı |
| Windows EXE | NOT TESTED | - | Paketleme yapılmadı |
| PowerShell / batch betikleri | NOT TESTED | - | Windows ortamı yok |

## 2. Bu ortamda çalıştırılan testler

**Komut:** `bash Tests/HostSim/run_host_tests.sh`
**Derleyici:** g++ 12.2.0, `-std=c++20 -O2 -Wall -Wextra -Wpedantic -Wshadow`
**Sonuç:** 123 test, 26.156 kontrol, 0 başarısız, 0 derleyici uyarısı.

Bu testler `NightPatrolSim` modülünün gerçek kaynak dosyalarını derler. Unreal Engine gerektirmezler ve motorla ilgili hiçbir şeyi doğrulamazlar.

| Test dosyası | Test | Kontrol | Kapsam |
| --- | --- | --- | --- |
| `test_main.cpp` | 29 | 105 | Ağ fiziği, bağlantı noktası seçimi, şehir yerleşimi |
| `test_missions.cpp` | 19 | 886 | 31 ana görev, hedefler, yan etkinlikler |
| `test_progression.cpp` | 10 | 336 | XP, seviye, yetenek ağacı, kostümler |
| `test_combat.cpp` | 19 | 236 | Saldırılar, kombo, kaçınma, Spider-Sense, odak, düşman canı |
| `test_ai.cpp` | 24 | 999 | Arketipler, algılama, karar verme, saldırı jetonları, boss modelleri |
| `test_world.cpp` | 22 | 23.594 | Güneş modeli, saat, hava durumu, trafik grafiği |
| **Toplam** | **123** | **26.156** | |

### Ağ fiziği (12 test)

| Test | Doğruladığı |
| --- | --- |
| `Swing_FreeFallMatchesAnalyticSolution` | Serbest düşüş analitik çözümle birebir aynı |
| `Swing_PendulumConservesEnergyAndMatchesBottomSpeed` | Enerji korunumu, en alttaki hız, ipin esnememesi, gerilimin negatif olmaması |
| `Swing_HangingAtRestCarriesGravityTension` | Dururken gerilim = yerçekimi |
| `Swing_RopeGoesSlackAboveTheAnchor` | İp itmez; bağlantı noktasının üstünde gevşer |
| `Swing_ReleasePreservesMomentum` | Bırakınca momentum korunur, uçuş analitik çözümle aynı |
| `Swing_JumpReleaseAddsUpwardBoost` | Sıçrayarak bırakma |
| `Swing_ReelInConservesAngularMomentum` | İp kısalırken açısal momentum korunur |
| `Swing_DragReducesPeakSpeed` | Hava direnci tepe hızını düşürür |
| `Swing_IntegrationErrorShrinksWithSubstep` | Alt adım küçülünce hata azalır |
| `Swing_MaxSpeedIsClamped` | Hız sınırı |
| `Swing_AttachRejectsOutOfRangeAnchors` | Menzil dışı bağlantı reddedilir |
| `Swing_SubstepCountAndZeroDeltaTime`, `Swing_IsDeterministic` | Alt adım sayısı, sıfır süre, determinizm |

### Bağlantı noktası seçimi (4 test)

Arama yönü geometrisi, ileri ve yukarıdaki noktanın tercih edilmesi, sağ-sol değişimi, geçersiz adayların reddi, determinizm.

### Şehir yerleşimi (13 test)

Dünya boyutu (3.6 km), en az 1500 bina, binaların çakışmaması, blok içinde kalması, yollara taşmaması, sokak ve bulvar açıklığının korunması, parklarda bina olmaması, dünya sınırları, kat ve yükseklik tutarlılığı, bölgeye göre yükseklik sıralaması, bütün bölge ve simge bina türlerinin bulunması, determinizm, farklı tohumların farklı şehir üretmesi.

### Görevler (19 test)

Katalogda tam 31 görev ve beş bölüm; her görevde benzersiz hedefler; ön koşulların zincir oluşturması; beş boss görevi; bölüm sonu görevleri; yeni oyun durumu; aynı anda tek ana görev; hedef ilerlemesi ve tamamlama; isteğe bağlı hedefin tamamlamayı engellememesi; olay türüyle birden çok hedefin ilerlemesi; başarısız görevin yeniden oynanabilmesi; 31 görevin baştan sona oynanması; kayıt aktarımı ve bozuk kaydın onarılması; yan etkinliklerin dünya içinde ve doğru uzaklıkta doğması; XP ve sayaçlar; zaman aşımı ve uzaklaşınca kaldırılma; determinizm; tür dağılımı; seçilen tür ve konumda etkinlik yerleştirme (`AddActivity`) ve yerleştirilen etkinliğin zaman aşımı.

### İlerleme (10 test)

XP eğrisinin artması; seviye atlama ve yetenek puanı; azami seviye sınırı; yetenek ağacının geçerliliği (benzersiz kimlik, ön koşul, dal); kazanılabilen toplam puanın bütün ağacı tam karşılaması (47); kilit açma kuralları; yeteneklerin istatistiklere yansıması; kostüm kilit koşulları; kayıt aktarımı; tutarsız kaydın reddedilmesi.

### Dövüş (19 test)

Saldırı kataloğu ve kombo zincirleri; saldırı evrelerinin sırası ve süreleri; yalnızca toparlanma evresinden zincirleme; hava saldırısının havada olmayı gerektirmesi; kombonun zaman aşımı; kombo hasar çarpanının artması ve tavanı; saldırının düşmana uygulanması; can bitince yenilgi; sersemletme ölçeri ve sersemlemiş düşmana ek hasar; sersemletme direnci; Spider-Sense'in en acil tehdidi seçmesi; kusursuz kaçınmanın ağır çekim ve odak vermesi; kaçınmanın yalnızca dokunulmazlık penceresinde koruması; hasar ve kombo sıfırlanması; kahramanın canı bitince yenilgi; bitiricinin tam odak gerektirmesi ve iyileştirmesi; gizli saldırı bonusu; gecikmeli can yenileme; sıfır sürenin güvenliği.

### Düşman AI (24 test)

Arketip tablosu; boss eşlemesi; görüş konisi ve menzili; görüş koşullarının menzili kısaltması; işitme; farkındalığın şüpheli ve alarm seviyelerine yükselmesi; alarmın sıfırlanana kadar kalması; görülmeyince azalması; gizlilik ve karanlığın algılamayı yavaşlatması; sesin şüphe uyandırması ama alarm vermemesi; habersiz ve şüpheli davranışlar; yakın dövüşte kovalama ve saldırı; sıra beklerken kanat çevirme; havadaki kahramana yaklaşım; uzaktan saldıranların mesafe tutması; hedef kaybolunca arama; sersemlemiş ve yenilmiş düşman; geri çekilmenin arketipe bağlı olması; boss özel saldırıları; kararların determinizmi; saldırı jetonu havuzu ve süresi dolan jetonlar; boss modellerinin geçerliliği; boss evreleri.

### Zaman, hava durumu ve trafik (22 test)

Öğle güneşinin yüksekliği ve gece yarısının ufkun altında olması; gün doğumu ve batımının simetrik olması; gece çarpanının sınırları ve tekdüzeliği; saatin ilerlemesi ve gün değişimi; saat ve dakika; geçiş olasılıklarının toplamı ve hava durumunun kendine dönmemesi; hedef yoğunlukların aralığı; yoğunlukların hedefe yaklaşması; ıslaklığın yağmurla artması ve kuruması; yıldırımın yalnızca fırtınada çakması; hava durumunun zamanla değişmesi; determinizm; görüş, işitme, tutunma ve rüzgâr koşulları; trafik grafiğinin düğüm ve kenar sayıları; grafiğin bağlantılılığı; en kısa yolun Manhattan mesafesine eşitliği; yolun sürekliliği; uç durumlar; sınır düğümlerinin dünya kenarında olması; şerit konumlarının sağ tarafta olması; en yakın düğüm; determinizm ve hatalı girdinin reddi.

### Geliştirme sırasında bulunan ve düzeltilen hatalar

| Hata | Sebep | Düzeltme |
| --- | --- | --- |
| Serbest düşüş testi başarısız | Test beklentisi tek adım varsayıyordu | Beklenti alt adım sayısına göre düzeltildi |
| Sarkaç tepe hızı beklenenden düşük | İlk çözücü (yarı örtük Euler + izdüşüm) her adımda enerji kaybediyordu | Velocity Verlet + konum tabanlı izdüşüme geçildi; hata %0.16'ya indi |
| Bırakma sonrası konum farkı | Test tek adım formülü kullanıyordu | Alt adım sayısını hesaba katan formüle geçildi |
| Hava direnci testi başarısız | Yardımcı işlev salınımın başında döngüden çıkıyordu | Sabit süreli ölçüme geçildi |
| Sokak açıklığı testi başarısız | Aynı bloktaki binalar da karşılaştırılıyordu | Yalnızca farklı bloktaki binalar karşılaştırılacak şekilde düzeltildi |
| Görüş koşulu iki kez uygulanıyordu | Algılama hızı hem menzil hem çarpan üzerinden kısalmıştı | Uzaklık terimi nominal görüş menzilini kullanacak şekilde düzeltildi |
| Yakın dövüş, görüş hattı yokken saldırıyordu | Karar mantığında görüş hattı denetimi eksikti | Görüş hattı yoksa kovalama eklendi |
| Süresiz yan etkinlikler havuzu dolduruyordu | Zaman sınırı olmayan etkinlikler hiç kaldırılmıyordu | Azami yaşam süresi (600 sn) eklendi |
| Beceri ağacı kilidi testte yanlış sırayla açılıyordu | Test, ön koşulu atlayan bir beceri açmaya çalışıyordu | Test düzeltildi |
| Kayıt aktarımı testi görevi tamamlamıyordu | Test, bir hedefi eksik bırakıyordu | Test düzeltildi |
| Hava durumu determinizm testi kısa pencerede ayırt edemiyordu | 300 saniyede hava durumu değişmiyordu | Pencere 1200 saniyeye çıkarıldı |
| Yeni yan etkinlik testi çöktü | Test, süresi dolmayan bir etkinliğin dolduğunu varsayıp boş sonuç vektörüne erişiyordu | Beklenti 180 saniyelik süreye göre düzeltildi, erişim koşulla korundu |

## 3. Kullanıcının bilgisayarında çalıştırılacak testler

### 3.1 Derleme ve otomasyon

| Adım | Komut | Beklenen |
| --- | --- | --- |
| Ortam denetimi | `Scripts\SetupEnvironment.ps1` | Çıkış kodu 0 |
| Proje dosyaları | `Scripts\GenerateProjectFiles.bat` | `NightPatrol.sln` oluşur |
| Derleme | `Scripts\BuildGame.bat Editor Development` | Çıkış kodu 0 |
| Otomasyon testleri | `Scripts\RunTests.bat` | Bütün `NightPatrol.*` testleri geçer |

### 3.2 Kamera ve hareket senaryoları (oyun içi)

Her senaryoda kamera, karakter, animasyon, çarpışma ve fizik ayrı ayrı değerlendirilir.

1. Düz yolda yürüme
2. Koşma
3. Sprint
4. Zıplama
5. Yüksek binadan düşme
6. Süper kahraman inişi
7. Binaya ağ atma
8. Uzun süre sallanma
9. Ağdan bırakılma
10. Başka binaya ağ atma
11. Duvara tırmanma (Aşama 3)
12. Duvar üzerinde koşma (Aşama 3)
13. Dövüşe girme (Aşama 3)
14. Düşmana bitirici hareket (Aşama 3)
15. Dar sokakta hareket
16. Bina köşesinden dönme
17. Kameranın farklı açılarda testi

### 3.3 Sistem testleri (oyun içi)

Talimatnamedeki 26. bölümde listelenen bütün kontroller (kamera, karakter hareketleri, ağ sistemi, dövüş, şehir, görevler, menü ve kayıt, ses ve müzik) oyun çalıştığında uygulanır ve sonuçları bu tabloya eklenir.

## 4. Zorunlu üç final test turu

Oyunun bütün sistemleri tamamlandığında uygulanır. **Henüz başlamadı.**

| Tur | İçerik | Durum |
| --- | --- | --- |
| Tur 1 | Teknik ve kod denetimi | NOT TESTED |
| Tur 2 | Gerçek oynanış testi | NOT TESTED |
| Tur 3 | Son profesyonel kalite kontrolü | NOT TESTED |

## 5. Performans ölçümleri

Ölçümler (FPS, CPU, GPU, RAM, VRAM, yükleme süresi, shader derleme süresi) ancak oyun çalıştığında alınır. Hedef değerler donanıma göre belirlenir; desteklenmeyen değerler vaat edilmez.

| Grafik ayarı | FPS | CPU | GPU | RAM | VRAM | Durum |
| --- | --- | --- | --- | --- | --- | --- |
| Low | - | - | - | - | - | NOT TESTED |
| Medium | - | - | - | - | - | NOT TESTED |
| High | - | - | - | - | - | NOT TESTED |
| Ultra | - | - | - | - | - | NOT TESTED |
