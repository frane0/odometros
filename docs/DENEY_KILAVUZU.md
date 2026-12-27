# Deney kılavuzu

Bu belge, final raporu için kart üzerindeki ölçümleri tek oturumda toplamak içindir. Konsol UART1 üzerindedir (GPIO_0[3] TX, GPIO_0[4] RX). Varsayılan seri port `COM7`, 115200 8N1.

IMU kapalıdır (`CONFIG_IMU_ENABLE 0`). Odometri yalnızca enkoder yaw kullanır. Şase ve motor sürüşü yoktur; miller elle çevrilir. Tekerlek yarıçapı, iz genişliği ve CPR yer tutucudur; metre cinsinden fiziksel doğruluk iddia edilmez.

## 0. Bir kez yapılacaklar

1. USB-TTL dönüştürücüyü UART1'e bağla. Cihaz Yöneticisi'nden COM numarasını not et.
2. Enkoder A/B hatlarının GPIO_0[5:8] üzerinde olduğunu doğrula. Gerekirse 5 V enkoder çıkışını 3.3 V'a indir.
3. Quartus Programmer ve WSL araç zincirinin hazır olduğunu kontrol et.

## 1. İmaj üret ve karta yükle

PowerShell:

```powershell
cd C:\git\odometros
powershell -ExecutionPolicy Bypass -File tools\experiments\build_and_copy.ps1
cd C:\git\risc-v-custom-core
powershell -ExecutionPolicy Bypass -File tools\update_kernel_mif.ps1 -Platform custom_core
```

İlk geçişte tam derleme gerekir. Sonraki hex güncellemelerinde betik derlenmiş RAM MIF'ini yeniler:

```powershell
cd C:\git\risc-v-custom-core
powershell -ExecutionPolicy Bypass -File tools\update_kernel_mif.ps1 -Platform custom_core -FullCompile
```

Programmer ile `output_files\RISC-V_Custom_Core.sof` yükle. `KEY[0]` ile resetle. COM7 UART1'dir. Kartta `i2c_demo` kalırsa UART1 sessizdir; o imaj UART2/RS-232 kullanır.

İlk açılışta seri terminalde `phase5` ve `shell ready` görünmelidir. Görünmezse COM portunu, TX/RX çaprazını ve SOF'u kontrol et.

## 2. Otomatik kampanya (özel çekirdek)

Windows Python + pyserial:

```powershell
cd C:\git\odometros
python -m pip install pyserial
python tools\experiments\run_campaign.py --port COM7 --platform custom_core
```

Betik sırası:

1. D0: `help`, `ps`, `uptime`
2. D1: `bench irq` (~1–2 s)
3. D2: `bench switch` (~1–2 s)
4. D3: `bench jitter` (~20 s, kartı elleme)
5. D4: `enc` — ENC0 milini yaklaşık 10 tur ileri, 10 tur geri; Enter; sonra ENC1
6. D5/D6: `odom` — 30 s boyunca tekerlekleri elle çevir

Çıktılar: `results\custom_core\summary.md`, `uart.log`, `enc.csv`, `odom_raw.csv`.

Yalnızca zamanlama ölçmek için:

```powershell
python tools\experiments\run_campaign.py --port COM7 --platform custom_core --skip-manual
```

## 3. NEORV32 karşılaştırması

Aynı kabloyu bozmadan SOF değiştir:

```powershell
cd C:\git\risc-v-custom-core
powershell -ExecutionPolicy Bypass -File tools\update_kernel_mif.ps1 -Platform neorv32
```

`output_files_neorv32\NEORV32_Custom_SoC.sof` yükle, resetle, sonra:

```powershell
cd C:\git\odometros
python tools\experiments\run_campaign.py --port COM7 --platform neorv32
```

Yalnızca kesme gecikmesini yenilemek için:

```powershell
python tools\experiments\run_campaign.py --port COM7 --platform neorv32 --irq-only
```

D4 enkoder turları ikinci platformda tekrarlanabilir; zaman yoksa `--skip-manual` yeter, D1–D3 karşılaştırması asıl hedeftir.

## 4. FPGA kaynakları

Hex değişince LE sayısı çok az kayabilir. Her iki proje için Compilation Report veya:

- `C:\git\risc-v-custom-core\output_files\RISC-V_Custom_Core.fit.summary`
- `C:\git\risc-v-custom-core\output_files\RISC-V_Custom_Core.sta.rpt` (Fmax)
- `C:\git\risc-v-custom-core\output_files_neorv32\NEORV32_Custom_SoC.fit.summary`
- `C:\git\risc-v-custom-core\output_files_neorv32\NEORV32_Custom_SoC.sta.rpt`

Sayıları `docs\SONUC_VERI.md` içindeki D7 satırlarına yaz.

Mevcut (çekirdek hex öncesi) değerler:

| | Özel SoC | NEORV32 SoC |
|---|---|---|
| LE | 7374 / 33216 | 5554 / 33216 |
| Register | 2572 | 2764 |
| Çarpan | 8 | 0 |
| Fmax | 29.15 MHz | 62.59 MHz |
| 24.074 MHz setup slack | +7.237 ns | +25.560 ns |

## 5. Raporu doldurma

`summary.md` sonundaki yer tutucuları ve `SONUC_VERI.md` listesini kullanarak `docs\RTOS_ARA (Prism copy)\ArgeTemplate.tex` içindeki `[D1_...]` alanlarını değiştir. QEMU çıktısı rapora yazılmaz.

## 6. Sık hatalar

| Belirti | Bakılacak yer |
|---|---|
| `shell yanit vermedi` | COM7/UART1; SOF'un `kernel.mif` ile derlendiği; `i2c_demo` UART1'e yazmaz |
| `bench done` gelmiyor | Reset; başka terminal portu tutuyor olabilir |
| `$ODO` yok | `odom imu missing` ve `odom calib ok` sonrası satır gelmeli |
| Encoder sayacı değişmiyor | A/B pinleri, seviye, ortak GND |
| MIF güncellemesi eski hex | `build_and_copy.ps1` yeniden çalıştır |

Yalıtım (PMP/U-mode) ve BNO055 bu kampanyada ölçülmez.
