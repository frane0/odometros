# Kampanya özeti (neorv32)

- Port: COM7
- Platform: neorv32

## D1 kesme gecikmesi
- n=1000 medyan=40 p95=44 max=44 çevrim
- medyan=1 p95=1 max=1 us

## D2 görev geçişi
- n= medyan= p95= max= çevrim
- medyan= p95= max= us

## D3 jitter ve deadline
- n= tepe= çevrim
- miss= /  peak_ppm=

## D4 encoder
Atlandi (--irq-only).

## D5 odometri
- ornek=0 imu_son= enc_err= drop= ovf=
- tick araligi medyan= max=

## D6 Q16.16 / IEEE-754
```
(ornek yok)
```

## Rapora aktarilacak yer tutucular
- D1_IRQ_MED_CYC=40
- D1_IRQ_P95_CYC=44
- D1_IRQ_MAX_CYC=44
- D1_IRQ_MED_US=1
- D2_SW_MED_CYC=[D2_SW_MED_CYC]
- D2_SW_P95_CYC=[D2_SW_P95_CYC]
- D2_SW_MAX_CYC=[D2_SW_MAX_CYC]
- D2_SW_MED_US=[D2_SW_MED_US]
- D3_JITTER_PEAK_CYC=[D3_JITTER_PEAK_CYC]
- D3_JITTER_PEAK_PPM=[D3_JITTER_PEAK_PPM]
- D3_DEADLINE_MISS=[D3_DEADLINE_MISS]
- D3_DEADLINE_N=[D3_DEADLINE_N]
- D5_ODO_N=[D5_ODO_N]
- D5_ENC_ERR=[D5_ENC_ERR]
- D5_DROP=[D5_DROP]
- D5_OVF=[D5_OVF]
