# Erişim Raporu

**Tarih:** 2026-12-05
**Ortam:** Arena AI çalışma ortamı (Linux sandbox), depo: `/home/user/fps`

Bu rapor, bu oturumda ölçülen gerçek erişim durumunu gösterir. Erişim olmayan hiçbir özellik "var" gibi gösterilmemiştir.

## 1. Ölçülen ortam

| Öğe | Ölçüm |
| --- | --- |
| İşletim sistemi | Debian GNU/Linux 12 (bookworm), çekirdek 6.1.158, x86_64 |
| CPU | Intel Xeon @ 2.60 GHz, 2 vCPU |
| RAM | 3.8 GiB (takas yok) |
| GPU | Yok (`/dev/dri` yok) |
| Disk | 21 GB toplam, 20 GB boş |
| Kullanıcı | uid 1001, sudo grubunda, root değil |
| Derleyici | g++ 12.2.0 (Linux) |
| Araçlar | git, gh, python3 3.11, node, npm, make, zip |
| Bulunmayan araçlar | PowerShell, wine, cmake, ninja, MSVC (`cl`), MSBuild, .NET, Git LFS |

## 2. Erişim sınıflandırması

| Yetki / kaynak | Durum | Kanıt |
| --- | --- | --- |
| İşletim sistemi (çalışma ortamı) | ERİŞİM VAR | Linux sandbox |
| Kullanıcının Windows bilgisayarı | ERİŞİM YOK | Bu ortam kullanıcının bilgisayarı değildir |
| Terminal | ERİŞİM VAR | bash |
| PowerShell | ERİŞİM YOK | `pwsh` ve `powershell` bulunamadı |
| Dosya sistemi (depo) | ERİŞİM VAR | `/home/user/fps`, okuma ve yazma |
| Dosya oluşturma ve düzenleme | ERİŞİM VAR | Bu turdaki bütün dosyalar yazıldı |
| Yönetici yetkisi | ERİŞİM SINIRLI | root değil; sistem paketi kurulamaz |
| İnternet | ERİŞİM SINIRLI | Yalnızca `github.com`, `api.github.com`, `codeload.github.com`, `registry.npmjs.org`, `pypi.org`, `files.pythonhosted.org` |
| `unrealengine.com`, `dev.epicgames.com`, `fab.com` | ERİŞİM YOK | `curl` çıkış kodu 35 (bağlantı engellendi) |
| İndirme yetkisi | ERİŞİM SINIRLI | Yalnızca izinli sunuculardan |
| Uygulama çalıştırma | ERİŞİM VAR | g++, python3, node |
| Git | ERİŞİM VAR | yerel depo ve `origin` bağlantısı |
| Git LFS | ERİŞİM YOK | `git lfs` bulunamadı |
| GitHub | ERİŞİM VAR | `gh auth status`: `dkucukekiz-cloud` olarak girişli |
| Unreal Engine 5 kurulu mu | ERİŞİM YOK | Dosya sistemi aramasında Unreal veya Epic dosyası bulunmadı |
| Epic Games Launcher | ERİŞİM YOK | Aynı arama |
| Visual Studio | ERİŞİM YOK | Linux ortamı; MSVC araçları yok |
| UE proje dosyası oluşturulabiliyor mu | ERİŞİM VAR (metin olarak) | `.uproject`, `Source/`, `Config/` yazıldı; editörde açılışı doğrulanmadı |
| C++ derleyicisi (UE için) | ERİŞİM YOK | UE yalnızca kendi araç zinciriyle (MSVC + UnrealBuildTool) derlenir |
| C++ derleyicisi (bağımsız modül için) | ERİŞİM VAR | g++ ile `NightPatrolSim` derlendi ve test edildi |
| UnrealBuildTool | ERİŞİM YOK | Motor kurulu değil |
| Unreal Automation Tool | ERİŞİM YOK | Motor kurulu değil |
| Donanım UE5 için yeterli mi | ERİŞİM YOK | 2 vCPU, 3.8 GiB RAM, GPU yok |

## 3. İlk yanıtta istenen soruların kesin cevapları

| Soru | Cevap |
| --- | --- |
| Bilgisayara erişebiliyor musun? | **Kullanıcının bilgisayarına hayır.** Yalnızca bu Linux çalışma ortamına ve depoya erişim var. |
| Unreal Engine 5'i kurabiliyor musun? | **Hayır.** Bu ortamda kurulamaz: işletim sistemi Linux, GPU yok, RAM 3.8 GiB, Epic sunucularına erişim yok ve kurulum Epic hesabıyla giriş gerektirir. |
| Unreal Engine 5'i açabiliyor musun? | **Hayır.** Motor kurulu değil. |
| C++ derleyebiliyor musun? | **UE kodunu hayır.** Bağımsız `NightPatrolSim` modülünü g++ ile derleyip test edebiliyorum. |
| Proje dosyaları oluşturabiliyor musun? | **Evet, metin olarak.** `.uproject`, C++ kaynakları, yapılandırma, betikler ve belgeler oluşturuldu. `.uasset` ve `.umap` gibi ikili içerik dosyaları oluşturulamıyor. |
| Dosyaları ZIP yapabiliyor musun? | **Evet.** `zip` aracı mevcut. |
| GitHub'a erişebiliyor musun? | **Evet.** Giriş yapılmış durumda; dalda commit ve push yapılabiliyor. |
| Hangi işlemler için müdahalem gerekiyor? | Aşağıdaki bölümde listelenmiştir. |

## 4. Kullanıcı müdahalesi gereken işlemler

1. **Epic Games Launcher ve Unreal Engine 5.8 kurulumu** (Epic hesabıyla giriş gerekir).
2. **Visual Studio 2022** ve "Desktop development with C++" bileşenleri.
3. **Git LFS** kurulumu (`git lfs install`).
4. `Scripts\SetupEnvironment.ps1` betiğinin kullanıcının bilgisayarında çalıştırılması ve çıktısının paylaşılması.
5. Projenin derlenmesi; derleme hatası olursa hata metninin paylaşılması.
6. Editörde harita, Blueprint ve asset oluşturulması (ikili dosyalar bu ortamda üretilemiyor).
7. Karakter, animasyon, ses, müzik ve diğer varlıkların lisanslı kaynaklardan temin edilmesi.

## 5. Uygulanan kurtarma protokolü

Talimatnamedeki **Kurtarma D** ve **Kurtarma E** birlikte uygulanmıştır:

- Gerçek UE5 proje yapısı hazırlanmıştır (`.uproject`, `Source/`, `Config/`, `Content/`, `Plugins/`, `Build/`, `Scripts/`, `Documentation/`, `Tests/`, `README.md`, `.gitignore`).
- C++ sınıfları gerçek UE5 API'leri kullanılarak yazılmıştır; ancak bu ortamda motorla derlenemediği için **doğrulanmamış** olarak işaretlenmiştir.
- Kullanıcının bilgisayarında uygulanacak adımlar ve doğrulama yöntemleri `README.md` içinde sıralanmıştır.
- Proje başka bir oyun motoruna taşınmamıştır ve taşınmayacaktır.
