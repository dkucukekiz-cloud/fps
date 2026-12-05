# Lisans ve Fikrî Mülkiyet Durumu

**Tarih:** 2026-12-05

## 1. Uyarı

Bu proje, kullanıcının isteği doğrultusunda **"Spider-Man: Gece Devriyesi"** görünen adıyla yapılandırılmıştır. Ancak:

- **Spider-Man** adı, karakteri, kostüm tasarımı, örümcek ağı deseni, amblemi ve ilgili karakterler (Doctor Octopus, Vulture, Prowler, Kingpin dahil) **Marvel Characters, Inc.**'e aittir (The Walt Disney Company grubu).
- Spider-Man video oyunlarının yayın hakları, Marvel ile yapılan lisans kapsamında **Sony Interactive Entertainment**'a aittir; Insomniac Games'in *Marvel's Spider-Man* serisi bu kapsamda üretilmiştir.
- Bu ortamdan resmî kaynaklara erişilemediği için **güncel lisans durumu doğrulanamamıştır**.

**Sonuç:** Bu karakterleri, adları veya tasarımları ticari veya halka açık bir sürümde kullanmak için ilgili hak sahiplerinden lisans alınması gerekir. Hukuki danışmanlık alınması önerilir.

## 2. Projede alınan önlemler

Talimatnamedeki "gerekli haklar bulunmuyorsa özgün alternatif üret" kuralına uyularak:

| Konu | Uygulama |
| --- | --- |
| Kod ve sınıf adları | Tamamen özgün ve nötr: `ANPHeroCharacter`, `UNPSwingComponent`, `NightPatrol` |
| Dosya ve modül adları | ASCII ve nötr: `NightPatrol.uproject`, `NightPatrolHero` |
| Görünen ad | `Config/DefaultGame.ini` içinde `ProjectDisplayedTitle` alanında; tek yerden değiştirilebilir |
| Karakter tasarımı | Hiçbir Marvel kostümü, amblemi veya deseni üretilmedi veya projeye eklenmedi |
| Boss karakterleri | Özgün adlar ve özgün tasarımlar kullanılacak (bkz. `09_HikayeVeGorevler.md`) |
| Varlıklar | Depoda üçüncü taraf varlık yok |

Proje, lisans alınırsa aynı kodla "Spider-Man" markası altında yayınlanabilir; lisans alınmazsa görünen ad ve varlıklar değiştirilerek özgün bir kahraman oyunu olarak yayınlanabilir.

## 3. Unreal Engine lisansı

- Unreal Engine, Epic Games'in lisansı altındadır. Oyun geliştirme için kullanım koşulları Epic Games Launcher ve https://www.unrealengine.com/download adresinde yer alır.
- Bu depoda Epic'in motor kaynak kodu veya ikili dosyaları **bulunmamaktadır**.
- Epic Games hesabı bilgileri depoya konulmaz; giriş işlemi otomatikleştirilmemiştir.

## 4. Üçüncü taraf varlık lisansları

- Her varlığın lisansı `Documentation/AssetManifest.csv` dosyasına kaydedilir.
- Lisansı belirsiz varlık kullanılmaz.
- Ticari kullanım izni olmayan varlıklar (örneğin CC BY-NC) ticari sürümde kullanılmaz.
- Atıf gerektiren varlıkların listesi sürüm notlarında yer alır.

## 5. Müzik ve ses

- Müzikler kaldırılmayacaktır; ancak yalnızca özgün besteler veya uygun lisanslı kayıtlar kullanılır.
- Bu depoda ses veya müzik dosyası yoktur.

## 6. Sorumluluk

Bu belge teknik bir değerlendirmedir, hukuki görüş değildir. Ticari yayın öncesinde bir fikrî mülkiyet hukukçusuna danışılmalıdır.
