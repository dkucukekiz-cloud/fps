# Şehir Tasarımı: Manhattan

**Durum:** Yerleşim verisi üretiliyor ve test edildi. Binalar henüz sahneye yerleştirilmedi.

## 1. Ölçüler

| Öğe | Değer |
| --- | --- |
| Dünya boyutu | 3.6 km x 3.6 km (360000 x 360000 cm) |
| Bulvar sayısı | 14 (30 m genişlik, kaldırım dahil) |
| Sokak sayısı | 46 (18 m genişlik, kaldırım dahil) |
| Yapı adası | 585 |
| Bina | **3238** |
| Simge bina | 7 |
| En yüksek bina | 539.6 m |

Bu sayılar `FNPCityGenerator` tarafından üretilir ve `Tests/HostSim/run_host_tests.sh --stats` komutuyla ölçülmüştür.

## 2. Bölgeler

| Bölge | Ada | Bina | En düşük (m) | Ortalama (m) | En yüksek (m) | Karakter |
| --- | --- | --- | --- | --- | --- | --- |
| Financial | 86 | 412 | 121.6 | 253.3 | 539.6 | Çok yüksek gökdelenler, yoğun cam cephe |
| Midtown | 106 | 589 | 79.8 | 186.8 | 444.6 | Yüksek ofis kuleleri, geniş bulvarlar |
| Commercial | 44 | 294 | 41.8 | 96.3 | 201.4 | Mağaza ve ofis karışımı |
| Residential | 153 | 1237 | 15.2 | 43.9 | 121.6 | Apartmanlar, ara sokaklar |
| Industrial | 22 | 69 | 11.4 | 21.5 | 45.6 | Depolar, atölyeler |
| Civic | 9 | 26 | 22.8 | 43.1 | 68.4 | Hastane, karakol, mahkeme |
| Entertainment | 8 | 53 | 34.2 | 73.9 | 148.2 | Neon tabelalar, tiyatrolar |
| Park | 45 | 0 | - | - | - | Ağaçlık, yürüyüş yolları, gölet |
| Waterfront | 112 | 558 | 11.4 | 25.8 | 68.4 | Kıyı, depolar, iskeleler |

## 3. Simge binalar

| Tür | Bölge | Yükseklik |
| --- | --- | --- |
| Süper uzun kule | Financial | 541 m |
| Kule (sivri uçlu) | Midtown | 443 m |
| Art deco kule | Midtown | 381 m |
| Neon kule | Entertainment | 150 m |
| Saat kulesi | Residential | 120 m |
| Mahkeme binası | Civic | 60 m |
| Stadyum | Industrial | 45 m |

Simge binaların geometrisi elle tasarlanacaktır; üretici yalnızca yerlerini ve ölçülerini belirler.

## 4. 1500+ bina hedefinin teknik değerlendirmesi

Üretici 3238 bina üretmektedir. Bu sayı tek tek aktör (actor) olarak sahneye konursa performans kabul edilemez olur. Planlanan yaklaşım:

| Konu | Yaklaşım |
| --- | --- |
| Geometri | Bölgeye göre modüler bina kitaplığı; Geometry Script ve PCG ile birleştirme |
| Çizim | Tekrar eden parçalar için Hierarchical Instanced Static Mesh; Nanite etkin |
| Uzak bölgeler | World Partition akış hücreleri ve HLOD |
| Gölge | Virtual Shadow Maps |
| Aydınlatma | Lumen GI; pencereler emisyonlu; sokak lambaları sınırlı sayıda dinamik ışık |
| Çarpışma | Ağ bağlantısı ve karakter için basitleştirilmiş kutu çarpışması |
| Yollar | Şerit çizgileri ve kavşaklar için ızgara tabanlı yol grafiği |
| Navigasyon | Oyuncu çevresinde dinamik NavMesh |

**Sonuç:** 1500+ bina hedefi, doğru araçlarla (instancing, Nanite, World Partition, HLOD) ulaşılabilirdir. Kesin performans ancak sahnede ölçülebilir; ölçülmeden bir FPS vaat edilmez.

## 5. Şehirde yaşam (planlanan)

- Yayalar: oyuncu çevresinde doğan, yürüyen, tepki veren NPC'ler.
- Araçlar: şerit grafiğinde ilerleyen trafik; kavşaklarda trafik ışıkları.
- Polis araçları ve ambulanslar: olaylara tepki.
- Sokak olayları ve rastgele suçlar: yan görev sistemi tarafından tetiklenir.
- NPC tepkileri: ses algılama, kaçınma, yardım çağırma.

## 6. Zaman ve hava durumu (planlanan)

- Gün, akşam, gece, gün doğumu, gün batımı.
- Yağmur, yoğun yağmur, sis, fırtına.
- Yağmur: zemini ıslatır (malzeme parametreleri), yansımaları değiştirir, sesi etkiler, görüş mesafesini azaltır.
- Hava durumu yalnızca görsel değildir; AI görüş mesafesi ve sallanma fiziği de etkilenir.

## 7. Üreticinin doğrulanan özellikleri

Ana bilgisayar testleriyle doğrulananlar:

- Dünya tam 3.6 km x 3.6 km'dir.
- En az 1500 bina üretilir.
- Hiçbir bina birbiriyle çakışmaz.
- Binalar kendi adalarının içinde kalır ve yollara taşmaz.
- Farklı adalardaki binalar arasında sokak ve bulvar genişliği korunur.
- Parklarda bina yoktur.
- Bütün binalar dünya sınırları içindedir.
- Kat sayısı ile yükseklik tutarlıdır.
- Bölgeye göre yükseklik sıralaması doğrudur (Financial > Residential, Midtown > Industrial).
- Dokuz bölge türünün hepsi ve yedi simge bina bulunur.
- Aynı tohum aynı şehri, farklı tohum farklı şehir üretir.

## 8. Sıradaki adımlar

1. Bölge başına bina stil kitaplığının oluşturulması (varlıklar).
2. `NightPatrolWorld` içinde yerleşimi sahneye aktaran bileşenin yazılması.
3. World Partition'lu ana haritanın oluşturulması.
4. Yol grafiği, trafik ve yaya sistemleri.
5. Zaman ve hava durumu sistemleri.
6. Performans ölçümü ve ayarlama.
