# CI İş Akışları (GitHub Actions)

Bu klasördeki iki dosya GitHub Actions iş akışıdır. **Bilerek `.github/workflows/` altına konulmadı.**

## Neden?

Bu depoya erişen GitHub App'in `workflows` izni yok. GitHub, `workflows` izni olmayan bir uygulamanın `.github/workflows/` altında dosya oluşturmasına veya değiştirmesine izin vermez; push reddedilir:

```
refusing to allow a GitHub App to create or update workflow ... without `workflows` permission
```

Bu yüzden iş akışları burada bekletiliyor.

## Etkinleştirme

1. GitHub'da depoya gidin: `Settings > Actions > General`.
2. **Workflow permissions** bölümünde `Read and write permissions` seçin ve kaydedin.
3. Dosyaları kopyalayın:

```powershell
New-Item -ItemType Directory -Force .github\workflows
Copy-Item .\Scripts\CI\host-sim-tests.yml .github\workflows\
Copy-Item .\Scripts\CI\ue-build-selfhosted.yml .github\workflows\
git add .github\workflows
git commit -m "Enable GitHub Actions workflows"
git push
```

## Dosyalar

| Dosya | Ne yapar |
| --- | --- |
| `host-sim-tests.yml` | Her push ve pull request'te Ubuntu üzerinde `Tests/HostSim/run_host_tests.sh` çalıştırır (g++). Motor gerekmez |
| `ue-build-selfhosted.yml` | Yalnızca elle çalıştırılır. `UE5` etiketli, kendi kendine barındırılan bir Windows çalıştırıcısında projeyi üretir, derler ve paketler |
