# Kampanya özeti (custom_core)

- Port: COM7
- Platform: custom_core

## D1 kesme gecikmesi
- n=1000 medyan=7 p95=8 max=8 çevrim
- medyan=0 p95=0 max=0 us

## D2 görev geçişi
- n=1000 medyan=490 p95=490 max=2332 çevrim
- medyan=20 p95=20 max=96 us

## D3 jitter ve deadline
- n=1000 tepe=1 çevrim
- miss=0 / 1000 peak_ppm=2

## D4 encoder
ENC0/ENC1 kayitlari uart.log ve enc.csv icindedir.

## D5 odometri
- ornek=1246 imu_son=0 enc_err=19 drop=0 ovf=0
- tick araligi medyan=24 max=25

## D6 Q16.16 / IEEE-754
```
FAIL C:\git\odometros\results\custom_core\odom_raw.csv: pos_err_mm=4.0955 heading_err_rad=0.011927 overflows=0 q16_mm=(72,304) float_mm=(74.919,307.984)
```

## Rapora aktarilacak yer tutucular
- D1_IRQ_MED_CYC=7
- D1_IRQ_P95_CYC=8
- D1_IRQ_MAX_CYC=8
- D1_IRQ_MED_US=0
- D2_SW_MED_CYC=490
- D2_SW_P95_CYC=490
- D2_SW_MAX_CYC=2332
- D2_SW_MED_US=20
- D3_JITTER_PEAK_CYC=1
- D3_JITTER_PEAK_PPM=2
- D3_DEADLINE_MISS=0
- D3_DEADLINE_N=1000
- D5_ODO_N=1246
- D5_ENC_ERR=19
- D5_DROP=0
- D5_OVF=0
