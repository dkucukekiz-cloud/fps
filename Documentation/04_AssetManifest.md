# Asset Manifest

**Tarih:** 2026-12-05
**Durum:** Hiçbir varlık projeye eklenmedi. Bu depoda üçüncü taraf model, doku, animasyon, ses veya müzik dosyası **bulunmamaktadır**.

## 1. Kurallar

1. Lisansı belirsiz hiçbir dosya kullanılmaz.
2. Bir varlık, indirme bağlantısı doğrulanmadan ve lisansı kaydedilmeden projeye eklenmez.
3. Her varlık için aşağıdaki alanlar doldurulur ve `Documentation/AssetManifest.csv` dosyasına bir satır eklenir.
4. Ticari yayın planlanıyorsa ticari kullanım izni olmayan varlıklar (örneğin CC BY-NC) kesinlikle kullanılmaz.

## 2. Manifest alanları

| Alan | Açıklama |
| --- | --- |
| Asset adı | Dosya veya paket adı |
| Kaynak | Platform (Fab, Sketchfab, Mixamo, Unreal Engine içeriği, özgün üretim) |
| İndirme adresi | Doğrulanmış bağlantı |
| Dosya formatı | FBX, glTF, PNG, WAV, OGG vb. |
| Lisans | Lisans adı ve sürümü |
| Kullanım izni | Projede kullanılabilir mi |
| Ticari kullanım izni | Evet / Hayır |
| Atıf gerekliliği | Evet / Hayır ve biçimi |
| Boyut | MB |
| Unreal Engine uyumluluğu | Hangi sürümde denendi |
| Projedeki kullanım yeri | Hangi sistem veya klasör |

## 3. Aday kaynaklar

Bu ortamdan `fab.com`, `sketchfab.com` ve `mixamo.com` adreslerine erişilemediği için aşağıdaki sitelerin içeriği **doğrulanmamıştır**. Yalnızca resmî ana sayfa adresleri bilgi olarak verilmiştir.

| Platform | Adres | Not |
| --- | --- | --- |
| Fab (Epic Games) | https://www.fab.com | Epic'in varlık platformu; lisans türü her varlıkta farklıdır |
| Sketchfab | https://sketchfab.com | İndirme için hesap gerekir; lisans modele göre değişir |
| Mixamo (Adobe) | https://www.mixamo.com | Karakter ve animasyonlar; Adobe hesabı gerekir |
| Unreal Engine örnek içeriği | Editör içinden | Epic içerik lisansı; motorla birlikte gelir |

## 4. İhtiyaç listesi

Her satır bir varlık grubudur. "Kaynak durumu" sütunu, bu varlıkların henüz seçilmediğini gösterir.

| # | Varlık grubu | Adet | Format | Kullanım yeri | Kaynak durumu |
| --- | --- | --- | --- | --- | --- |
| 1 | Kahraman iskeleti ve modeli | 1 | FBX / glTF | `Content/Hero/` | KAYNAK BEKLENİYOR |
| 2 | Kahraman animasyonları (Idle, Walk, Run, Sprint, Jump, Fall, Landing, Hero Landing, Web Swing, Web Zip, Web Release, Air Trick, Wall Run, Wall Crawl, Wall Climb, Ceiling Crawl, Combat Idle, Punch, Kick, Dodge, Counter, Finisher, Damage, Stun, Recovery) | 26+ | FBX | `Content/Hero/Animations/` | KAYNAK BEKLENİYOR |
| 3 | Kahraman kostümleri (klasik, siyah, teknolojik, zırhlı, özgün) | 5+ | FBX + doku | `Content/Hero/Costumes/` | KAYNAK BEKLENİYOR |
| 4 | Yaya NPC modelleri ve animasyonları | 6+ varyant | FBX | `Content/Characters/Civilians/` | KAYNAK BEKLENİYOR |
| 5 | Düşman modelleri (sokak çetesi, silahlı, kalkanlı, ağır, drone operatörü, keskin nişancı) | 6+ | FBX | `Content/Characters/Enemies/` | KAYNAK BEKLENİYOR |
| 6 | Boss modelleri ve özel animasyonları | 5 | FBX | `Content/Characters/Bosses/` | KAYNAK BEKLENİYOR |
| 7 | Araçlar (otomobil, taksi, polis, ambulans, kamyon, otobüs) | 6+ | FBX / glTF | `Content/Vehicles/` | KAYNAK BEKLENİYOR |
| 8 | Bina stil kitaplığı (her bölge için modüler parçalar) | 9 bölge | FBX / USD | `Content/City/Buildings/` | KAYNAK BEKLENİYOR |
| 9 | Simge binalar (7 adet) | 7 | FBX / USD | `Content/City/Landmarks/` | KAYNAK BEKLENİYOR |
| 10 | Yol, kavşak, kaldırım, şerit çizgileri | 1 set | FBX / USD | `Content/City/Roads/` | KAYNAK BEKLENİYOR |
| 11 | Sokak donanımı (sokak lambası, trafik ışığı, tabela, bank, çöp kutusu, yangın musluğu, metro girişi) | 1 set | FBX / glTF | `Content/City/Props/` | KAYNAK BEKLENİYOR |
| 12 | İnşaat alanı parçaları, köprü | 1 set | FBX | `Content/City/Construction/`, `Content/City/Bridges/` | KAYNAK BEKLENİYOR |
| 13 | Ağaç, çalı, çim | 1 set | FBX / USD | `Content/City/Vegetation/` | KAYNAK BEKLENİYOR |
| 14 | Malzemeler ve dokular (cephe, asfalt ıslak/kuru, cam, metal, beton, tuğla) | 20+ | PNG / EXR | `Content/City/Materials/` | KAYNAK BEKLENİYOR |
| 15 | Niagara efektleri (ağ çizgisi, ağ çarpışması, yağmur, su birikintisi, sis, kıvılcım, toz) | 10+ | Niagara | `Content/VFX/` | KAYNAK BEKLENİYOR |
| 16 | Müzikler (ana menü, serbest dolaşım, aksiyon, dövüş, 5 boss, görev, duygusal sahne, final) | 12+ | OGG / WAV | `Content/Audio/Music/` | KAYNAK BEKLENİYOR |
| 17 | Ses efektleri (ağ, rüzgâr, hava sürtünmesi, yumruk, tekme, adım, trafik, siren, yağmur, gök gürültüsü, NPC konuşmaları, şehir ambiyansı) | 60+ | WAV / OGG | `Content/Audio/SFX/` | KAYNAK BEKLENİYOR |
| 18 | Arayüz (ikonlar, yazı tipleri) | 1 set | PNG / TTF | `Content/UI/` | KAYNAK BEKLENİYOR |

## 5. Varlık seçilirken kontrol edilecekler

- **Lisans:** Ticari kullanım izni var mı? Atıf gerekiyor mu? Değiştirme izni var mı?
- **Teknik uyumluluk:** UE 5.8'e sorunsuz içe aktarılıyor mu? Ölçek ve eksen doğru mu?
- **Kalite:** Aynı sanat yönetimine uyuyor mu? Çözünürlük ve poligon sayısı projedeki diğer varlıklarla uyumlu mu?
- **Rig ve animasyon:** İskelet yapısı kahraman iskeletiyle uyumlu mu? Yeniden hedefleme gerekiyor mu?
- **Bütünlük:** Karakter, bina ve araç varlıkları birbiriyle orantılı mı?

## 6. Makine tarafından okunabilir manifest

`Documentation/AssetManifest.csv` dosyası yalnızca başlık satırını içerir. Her varlık eklendiğinde bir satır eklenir.
