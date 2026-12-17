# VisionDrive

[English](README.md) · [Performans ölçümleri](docs/benchmarks.md) · [Sürüm geçmişi](CHANGELOG.md)

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C) ![OpenCV](https://img.shields.io/badge/OpenCV-5.1-26744C) ![Windows](https://img.shields.io/badge/Windows-UCRT64-34465C) ![Version](https://img.shields.io/badge/version-v0.3.1-B46A14)

VisionDrive, yol görüntüsünde aracın bulunduğu şeridin sol ve sağ sınırlarını tahmin eder. Algılama adımlarını kare kare inceleyebilir, ham ve filtrelenmiş şerit konumlarını karşılaştırabilir, sonuçları video veya CSV olarak kaydedebilirsin.

Kaynak video · [Udacity, solidWhiteRight.mp4](https://github.com/udacity/CarND-LaneLines-P1/blob/master/test_videos/solidWhiteRight.mp4)

221 karelik otoyol videosunda üstel hareketli ortalama (EMA), tahmini şerit sapmasının kareler arasındaki ortalama değişimini **2,448 pikselden 0,959 piksele** düşürdü. EMA açıkken on arayüzsüz çalıştırmanın ortalaması **210,46 FPS** oldu. Ölçümler tek bir video ve bilgisayara ait.

## İlk karşılaştırma

[Kurulumu](#windows-kurulumu) tamamladıktan sonra proje klasöründe PowerShell aç.

```powershell
.\build-release\VideoPlayback.exe
.\build-release\VisionExport.exe --mode compare
```

**A** ile şerit analizini aç, **S** ile EMA filtresini değiştir. **Boşluk** ile duraklatıp **N** ile bir kare ilerle. **Esc** ile çıktığında ikinci komut solda kaynak görüntüyü, sağda analizi gösteren 2560 × 720 çözünürlükte sessiz bir MP4 üretir.

## Bir kare nasıl işlenir?

```mermaid
flowchart TD
    A[VideoEngine] --> B[Boyutlandırma, gri tonlama ve Gauss filtresi]
    B --> C[Canny kenarları ve yol maskesi]
    C --> D[Hough doğru parçaları]
    D --> E[Sol ve sağ ayrımı, doğru uydurma]
    E --> F[Ham şerit geometrisi]
    F --> G[İsteğe bağlı EMA filtresi]
    G --> H[Filtrelenmiş şerit geometrisi]
    F --> I[Görüntülenecek geometriyi seç]
    H --> I
    I --> J[Oynatma veya MP4 kaydı]
    F --> K[PerformanceMonitor]
    H --> K
    K --> L[Kare bazlı CSV ve özet rapor]
```

Algoritma, yamuk biçimindeki yol maskesinde bulduğu doğru parçalarını sol ve sağ olarak ayırır. İki sınırın alt uçları arasındaki orta noktayı şerit merkezi kabul eder. Örneğin görüntü merkezi 640 px ve şerit merkezi 714 px ise sapma **−74 px** olur. Şerit genişliği 572 px olduğunda yarı genişliğe göre normalize edilmiş sapma −74 / 286, yani **−%25,87** olur.

Bu değer görüntü üzerindeki konumu gösterir. Fiziksel mesafe veya güvenli direksiyon açısı vermez. VisionDrive çevrimdışı bir bilgisayarlı görü demosudur. Araç kontrolünde ve sürüş güvenliği kararlarında kullanılmamalıdır.

## Windows kurulumu

Test ortamında MSYS2 UCRT64, GCC 16.2, OpenCV 5.1, CMake 4.5 ve Ninja 1.13 kullanıldı. Proje OpenCV'nin core, imgproc, highgui, imgcodecs, videoio ve geometry modüllerini kullanır.

**MSYS2 UCRT64** terminalinde bağımlılıkları kur.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-opencv
```

**PowerShell** ile proje klasörünü aç. Aşağıdaki komutlar MSYS2'nin `C:\msys64` altında kurulu olduğunu varsayar. UCRT64 dizinini bu oturumda PATH'in başına eklemek, Windows'un uyumlu DLL dosyalarını bulmasına yardımcı olur.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DOpenCV_DIR=C:/msys64/ucrt64/lib/cmake/opencv5
cmake --build build-release
```

### Örnek video ve testler

Örnek medya dosyaları bu depoya dahil edilmemiştir. Video uygulamalarını çalıştırmadan önce kullanım iznine sahip olduğun bir videoyu `assets/videos/road.mp4` konumuna yerleştir. Tek görüntü demosu için `assets/road.png` konumuna bir yol fotoğrafı ekle. Benchmark sonuçları orijinal değerlendirme videosuna aittir.

```powershell
New-Item -ItemType Directory -Force -Path .\assets\videos | Out-Null
ctest --test-dir build-release --output-on-failure
```

v0.3.1 Release derlemesinde 15 CTest grubunun tamamı harici örnek medya olmadan başarıyla geçti. Dört MP4 çıktısı ayrıca tekrar okunarak doğrulandı.

## Uygulamalar

| Uygulama | İşlev |
|---|---|
| `VisionDrive.exe` | Tek bir görüntüyü analiz eder |
| `VideoPlayback.exe` | Videoyu kare kare gösterir, filtreyi ve oynatma hızını izlemeyi sağlar |
| `VisionBenchmark.exe` | EMA açık ve kapalı senaryoları pencere açmadan ve oynatma hızını sınırlamadan ölçer |
| `VisionExport.exe` | İşlenmiş videoyu MP4 olarak kaydeder ve tekrar okuyarak doğrular |

### Oynatma kontrolleri

| Tuşlar | İşlev |
|---|---|
| 1–4 | Orijinal görüntü, gri tonlar, bulanıklaştırma ve Canny |
| 5–7 | Yol maskesi, maske önizlemesi ve maskelenmiş kenarlar |
| 8, 9, 0, A | Hough çizgileri, sınıflandırma, şeritler ve geometri analizi |
| S, +, −, D | EMA aç/kapat, alpha artır/azalt ve varsayılana dön |
| F, P, E | Performans panelini aç/kapat, raporu yazdır, CSV ve TXT kaydet |
| Boşluk, N, B | Duraklat/devam et, bir kare ileri veya geri git |
| J, L, R, Esc | Beş saniye geri veya ileri sar, baştan başlat, çık |

Tek geçişe ait rapor için videoyu sarmadan sonuna kadar oynatıp **E** tuşuna bas. Kare geçmişi son yeniden başlatmadan itibaren toplanır. Oynatma zamanlaması her sarma işleminden sonra sıfırlanır ve elle ilerletilen kareleri dışarıda tutar. Önceki zamanlama yöntemini denemek için `--legacy-timing` seçeneğini kullan.

### Performans ölçümü ve video çıktıları

```powershell
.\build-release\VisionBenchmark.exe
.\build-release\VisionExport.exe --mode lane
.\build-release\VisionExport.exe --mode analysis
.\build-release\VisionExport.exe --mode full
.\build-release\VisionExport.exe --mode compare
.\build-release\VisionExport.exe --help
```

| Dizin | İçerik |
|---|---|
| `outputs/metrics` | Kare başına 31 sütunlu CSV |
| `outputs/reports` | İşlem istatistikleri ve oynatma zamanlaması |
| `outputs/benchmarks` | Çalıştırma bazlı CSV ve toplu özet |
| `outputs/videos` | Otomatik adlandırılan sessiz MP4 dosyaları |

Video çıktısında varsayılan codec `mp4v`. Kaynağın FPS değeri okunamazsa 25 FPS kullanılır. Video dışa aktarımı çevrimdışı gerçekleştirildiği için canlı oynatma FPS değeri telemetri panelinde gösterilmez. Doğrulama, kaydedilen kare sayısını, çözünürlüğü ve FPS değerini kontrol eder. Şeritlerin doğru konumda olup olmadığı ayrıca incelenmelidir.

## Sınırlar ve sonraki deneyler

- Sabit yol maskesi ve doğrusal şerit modeli kamera konumuna ve yol geometrisine duyarlıdır. Virajlar, kapanan çizgiler, yağmur ve gece görüntüleri ayrı testler gerektirir.
- Geçerli şerit geometrisi, algoritmanın kendi kontrollerini geçtiğini gösterir. Doğruluğu ölçmek için etiketli referans görüntüler gerekir.
- EMA gerçek bir şerit değişiminde tepkiyi geciktirebilir. Sapma değişimiyle birlikte tepki gecikmesi de ölçülmelidir.
- [Performans raporu](docs/benchmarks.md) test koşullarını ve arayüzsüz işlem kapasitesi ile oynatma hızı arasındaki farkı açıklar.

## Lisans

VisionDrive projesinin özgün kaynak kodları ve dokümantasyonu [MIT Lisansı](LICENSE) kapsamında sunulmaktadır.

Copyright (c) 2026 Yaşar Süha Ünal.

Harici bağımlılıklar ve değerlendirme materyalleri için [Üçüncü Taraf Bildirimleri](THIRD_PARTY_NOTICES.md) dosyasını inceleyebilirsin.
