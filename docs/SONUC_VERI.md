# Rapora işlenen ölçümler

Kaynak: `results/custom_core/` ve `results/neorv32/`. NEORV32 D1, `time` CSR düzeltmesinden sonraki yinelemedir.

## D1 kesme gecikmesi (timer IRQ, n=1000)

| Alan | custom_core | neorv32 |
|---|---|---|
| min çevrim | 7 | 36 |
| medyan çevrim | 7 | 40 |
| p95 çevrim | 8 | 44 |
| max çevrim | 8 | 44 |
| medyan µs | 0,29 | 1,66 |

## D2 görev geçişi (yield ping-pong, n=1000)

| Alan | custom_core | neorv32 |
|---|---|---|
| medyan çevrim | 490 | 2162 |
| p95 çevrim | 490 | 10211 |
| max çevrim | 2332 | 10219 |
| medyan µs | 20,4 | 89,8 |

## D3 jitter / deadline (n=1000)

| Alan | custom_core | neorv32 |
|---|---|---|
| tepe çevrim | 1 | 7 |
| tepe ppm | 2 | 14 |
| miss / n | 0 / 1000 | 0 / 1000 |

## D4 encoder

| Alan | custom_core | neorv32 |
|---|---|---|
| ENC0 hata | 19 | 19 |
| ENC1 hata | 0 | 0 |
| ENC0 aralık (sayım) | 14886 | 19237 |
| ENC1 aralık (sayım) | 19264 | 19212 |

Pololu 2823: 64 CPR motor mili, 30:1, x4 → 1920 sayım/çıkış turu.

## D5 odometri

| Alan | custom_core | neorv32 |
|---|---|---|
| satır | 1246 | 1179 |
| enc_err | 19 | 29 |
| drop | 0 | 0 |
| ovf | 0 | 0 |
| dt medyan / max | 24 / 25 | 26 / 27 |

## D6 Q16.16 vs IEEE-754

| Alan | custom_core | neorv32 |
|---|---|---|
| konum farkı mm | 4,0955 | 9,2274 |
| yönelim farkı rad | 0,011927 | 0,027122 |
| taşma | 0 | 0 |
| H4 | aştı | aştı |

## D7 kaynak (13:05 / 13:28 derlemeleri)

| Alan | custom_core | neorv32 |
|---|---|---|
| LE | 7373 | 5571 |
| yazmaç | 2572 | 2764 |
| bellek biti | 264960 | 264960 |
| çarpan | 8 | 0 |
| Fmax MHz | 29,35 | 71,36 |
| slack ns | 7,462 | 27,524 |

## Hipotezler

- H1: gerçekleşmedi
- H2 LE: gerçekleşmedi (özel SoC daha büyük)
- H2 kesme: gerçekleşti (7 vs 40 çevrim)
- H2 görev geçişi: gerçekleşti
- H3 jitter ve deadline: gerçekleşti; drop 0; enkoder hata sayacı 0 değil
- H4: gerçekleşmedi
