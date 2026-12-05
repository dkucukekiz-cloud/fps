# Yedekleme ve Git Planı

**Tarih:** 2026-12-05

## 1. Git deposu

| Konu | Uygulama |
| --- | --- |
| Depo | `dkucukekiz-cloud/fps` (GitHub) |
| Çalışma dalı | `arena/9ce4a6c4-fps` |
| Dal kuralı | Bütün geliştirme bu dalda yapılır; başka dala geçilmez |
| Commit dili | Anlamlı, kısa açıklamalı commit mesajları |
| Sürüm etiketleri | Önemli aşamalarda etiket (`v0.1.0` vb.) |

### Depoda tutulanlar

- `Source/` (C++ kaynakları)
- `Config/` (yapılandırma)
- `Scripts/` (kurulum, derleme, test, paketleme, yedekleme betikleri)
- `Documentation/` (belgeler, asset manifesti, raporlar)
- `Tests/` (ana bilgisayar testleri)
- `Build/` (paketleme kaynakları)
- `Scripts/CI/` (GitHub Actions iş akışları; etkinleştirme adımları `Scripts/CI/README.md` içinde)
- `NightPatrol.uproject`, `README.md`, `.gitignore`, `.gitattributes`

### Depoda tutulmayanlar (`.gitignore`)

- `Binaries/`, `Intermediate/`, `DerivedDataCache/`, `Saved/`
- IDE dosyaları (`.sln`, `.vs/`, `.vscode/`)
- Derlenmiş çıktılar (`.exe`, `.dll`, `.pdb`, `.obj`)
- Paketlenmiş oyun (`Saved/StagedBuilds/`, `Saved/Cooked/`)
- `Logs/`, `Tests/HostSim/build/`

## 2. Git LFS

**Gereksinim: Evet.** Unreal Engine varlıkları (`.uasset`, `.umap`) ve medya dosyaları büyük ikili dosyalardır; Git LFS olmadan depo kullanılamaz duruma gelir.

`.gitattributes` dosyası LFS filtrelerini tanımlar: `.uasset`, `.umap`, `.fbx`, `.obj`, görüntüler, ses dosyaları, yazı tipleri, paket dosyaları.

**Kurulum (ilk kez, varlık eklemeden veya klonlamadan önce):**

```powershell
git lfs install
```

**Uyarı:** LFS kurulu olmadan klonlanan bir depoda `.uasset` dosyaları yalnızca küçük işaretçi metinleri olarak iner ve editörde açılmaz. Bu durumda `git lfs pull` çalıştırılmalıdır.

**Bu ortamda:** Git LFS kurulu değildir. Depoda henüz ikili varlık bulunmadığı için sorun oluşturmaz. İlk `.uasset` eklenmeden önce kullanıcının bilgisayarında kurulmalıdır.

## 3. Yedekleme betiği

`Scripts\BackupProject.ps1`:

- Kaynak, yapılandırma, içerik, eklenti, betik, belge ve test klasörlerini zaman damgalı bir klasöre kopyalar.
- `BACKUP_MANIFEST.txt` dosyasına Git commit bilgisini ve dosya sayısı/boyut karşılaştırmasını yazar.
- Kopyayı doğrular: dosya sayısı ve toplam boyut kaynakla eşleşmezse hata verir.
- `-IncludeBinaries` ile `Binaries` ve `Intermediate` klasörleri de alınabilir (isteğe bağlı).
- `-Prune` ile eski yedekler silinir; silme işlemi onay ister.

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\BackupProject.ps1
powershell -ExecutionPolicy Bypass -File .\Scripts\BackupProject.ps1 -BackupRoot D:\Backups -Prune -Keep 10
```

## 4. Yedekleme planı (3-2-1 kuralı)

| Kopya | Nerede | Sıklık |
| --- | --- | --- |
| 1. kopya | Çalışma bilgisayarı (depo) | Sürekli |
| 2. kopya | GitHub (uzak depo) | Her commit sonrası push |
| 3. kopya | Harici disk veya farklı konum (`BackupProject.ps1`) | Haftada en az bir kez ve her önemli aşamadan önce |

## 5. Kurallar

- Kullanıcı dosyaları izinsiz silinmez.
- Çalışan sistem, yedek alınmadan değiştirilmez.
- Büyük değişiklikler geri dönüş yolu olmadan yapılmaz: her aşama ayrı commit'tir.
- Projenin tek kopyası bırakılmaz.
- Gizli bilgiler (Epic hesabı, belirteçler) depoya konulmaz.

## 6. Mevcut durum

- Depo yerel olarak başlatılmış, `origin` bağlantısı kurulmuştur.
- GitHub kimlik doğrulaması `gh` üzerinden yapılandırılmıştır.
- Henüz ikili varlık yoktur; LFS kurulumu ilk varlık eklenmeden önce yapılmalıdır.
