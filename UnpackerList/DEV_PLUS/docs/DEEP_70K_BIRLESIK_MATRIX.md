# DEEP 70.864 — TAM EVREN BİRLEŞİK MATRİSİ (iki motor, tek evren)

> godmod2 pipeline (imza motoru: DIE+PEiD+PackGenome süpürmesi) ⊕ HARDCORE_EAT gh_hardcore.py MOD-14 (28 teknik ailesi düz literal). Tüm sayılar canlı koşu verisinden okundu — elle sayı yazılmadı.


## 1. Evren kapsamı

| Motor | Repo | Satır | Not |
|---|---|---|---|
| godmod2 (P01–P07 sinyalleri) | 27.1K | 6.2G | imza vuruşları + kategori |
| HARDCORE_EAT (kalan havuz) | 43.2K | 727.3M | 28 aile teknik matrisi |
**Toplam işlenen: 70.3K / 70.9K manifest girdisi (durum dağılımı: {'done': 27015, 'fail_dl': 164, 'fail_tar': 130, 'empty': 42, 'pending': 43513})**


## 2. HARDCORE_EAT teknik aile matrisi (kalan havuz — ölçülen)

| teknik ailesi | vuruş | repo |
|---|---|---|
| crypto_alg | 1.2M | 21.2K |
| sig_scan | 387.7K | 12.0K |
| binary_ops | 252.2K | 7.8K |
| oep_trace | 68.1K | 7.5K |
| devirt_vm | 520.2K | 6.5K |
| py_unpack | 544.5K | 6.1K |
| pe_meta | 163.5K | 5.8K |
| wxapkg | 290.7K | 5.5K |
| js_deobf | 260.8K | 5.3K |
| firmware | 142.6K | 3.9K |
| classic_pk | 69.6K | 3.8K |
| iat_rebuild | 128.9K | 3.0K |
| asar_elec | 46.1K | 2.9K |
| entropy_an | 87.5K | 2.8K |
| mem_dump | 46.5K | 2.7K |
| emu_unpack | 47.0K | 2.4K |
| game_eng | 115.6K | 2.4K |
| jvm_deobf | 65.8K | 2.3K |
| android_dex | 175.1K | 2.3K |
| detour_hook | 27.4K | 2.0K |
| themida_sig | 28.7K | 1.5K |
| installer | 112.1K | 1.4K |
| anti_debug | 19.2K | 1.4K |
| net_obfus | 88.8K | 1.2K |
| vmp_sig | 9.9K | 1.0K |
| upx_sig | 14.0K | 797 |
| autoit_a3x | 2.8K | 567 |
| enigma_sig | 21.9K | 537 |

## 3. godmod2 imza aileleri (ilk 27K — en yaygın 30)

| imza ailesi | vuruş | repo |
|---|---|---|
| NAME:dnspy | 165.5M | 7.7K |
| NEWMAGIC | 81.1M | 18.5K |
| NAME:de4dot | 30.4M | 12.7K |
| NAME:mpress | 9.2M | 19.9K |
| NAME:mew | 8.0M | 20.9K |
| NAME:upx | 6.9M | 9.7K |
| NAME:wise | 3.0M | 20.4K |
| NAME:lzma | 2.2M | 7.8K |
| NAME:ilspy | 1.6M | 11.1K |
| FNAME_PACKER:deobfusc | 819.5K | 3.9K |
| NAME:semaphore | 739.5K | 8.7K |
| NAME:nsis | 529.8K | 16.3K |
| CONST:UINT32_MAX | 520.7K | 17.3K |
| NAME:epack | 442.8K | 12.7K |
| NAME:confuserex | 343.2K | 3.2K |
| NAME:nprotect | 288.8K | 11.9K |
| NAME:diet | 256.4K | 2.6K |
| NAME:vmprotect | 231.4K | 2.8K |
| NAME:netreactor | 187.5K | 735 |
| NAME:clisecure | 180.1K | 3.3K |
| NAME:telock | 166.5K | 6.7K |
| NAME:smartassembly | 143.2K | 3.2K |
| CONST:INT32_MAX | 136.2K | 12.7K |
| FILENAME:lzma | 120.4K | 7.0K |
| VER:upx | 111.0K | 1.8K |
| NAME:zstd | 93.0K | 777 |
| NAME:themida | 89.7K | 1.6K |
| NAME:reflector | 89.5K | 3.6K |
| NAME:legu | 84.0K | 7.3K |
| FNAME_PACKER:confuserex | 76.5K | 2.6K |

## 4. Kategori bazlı kapsam (manifest done + hardcore ok)

| Kod | Kategori | godmod2 repo |
|---|---|---|
| A3X | 22 |
| ASR | 464 |
| CFX | 2504 |
| D4 | 10588 |
| DET | 88 |
| DRX | 5042 |
| EAZ | 48 |
| EMU | 1662 |
| ENG | 70 |
| KPE | 290 |
| NTR | 270 |
| SMA | 20 |
| THM | 1024 |
| UPX | 2601 |
| VMP | 2364 |

## 5. En zengin 25 repo — HARDCORE_EAT puanı

| # | repo | puan | satır | teknikler |
|---|---|---|---|---|
| 1 | 1llu50ry/typemorph | 1248.5 | 49.2K | sig_scan,entropy_an,autoit_a3x,crypto_alg |
| 2 | sjkim1127/Reversecore_MCP | 1197.5 | 171.7K | sig_scan,entropy_an,crypto_alg,binary_ops |
| 3 | HiyokoSauna37/claudecode-re-toolkit | 1119.5 | 39.2K | crypto_alg,sig_scan,binary_ops,android_dex |
| 4 | Takopipipi/CTPAX | 1113.5 | 26.3K | crypto_alg,binary_ops,py_unpack,sig_scan |
| 5 | Last-emo-boy/rikune | 1079.5 | 101.1K | crypto_alg,binary_ops,sig_scan,pe_meta |
| 6 | mephisto-mert/OmniReverse-Studio | 1067.5 | 16.0K | binary_ops,sig_scan,android_dex,crypto_alg |
| 7 | xlfj5211/reverse-engineering-project | 1026.5 | 8.4K | android_dex,entropy_an,upx_sig,sig_scan |
| 8 | NetVar1337/SlopStation | 1005.0 | 148.9K | entropy_an,devirt_vm,emu_unpack,crypto_alg |
| 9 | BobbyCodes-dev/bobbypin | 1001.5 | 30.4K | asar_elec,crypto_alg,anti_debug,android_dex |
| 10 | walkthestars/toothpick | 995.5 | 57.6K | crypto_alg,binary_ops,emu_unpack,pe_meta |
| 11 | Henglie/OlderShellsCK | 986.5 | 17.1K | crypto_alg,classic_pk,mem_dump,devirt_vm |
| 12 | xiaobaga281/dsh-rea-restore | 984.0 | 40.9K | crypto_alg,sig_scan,entropy_an,android_dex |
| 13 | president-xd/revula | 975.5 | 34.0K | android_dex,binary_ops,entropy_an,sig_scan |
| 14 | maya-thorne/dotnet-packer-forensics | 966.5 | 45.8K | binary_ops,pe_meta,entropy_an,crypto_alg |
| 15 | lingbol088-spec/local-binary-index | 957.5 | 6.1K | devirt_vm,crypto_alg,anti_debug,pe_meta |
| 16 | sanyin/plainseek | 954.0 | 19.6K | crypto_alg,binary_ops,upx_sig,emu_unpack |
| 17 | TommasoZini/pe-triage-unpacking | 953.0 | 12.6K | crypto_alg,sig_scan,binary_ops,entropy_an |
| 18 | Minglink/dsh-infinite-gen-5 | 946.5 | 85.4K | crypto_alg,binary_ops,devirt_vm,pe_meta |
| 19 | ip2867/ctf-re-tool | 941.5 | 61.3K | crypto_alg,asar_elec,android_dex,sig_scan |
| 20 | eobi/Nemesis_analyst | 941.0 | 14.0K | entropy_an,crypto_alg,pe_meta,autoit_a3x |
| 21 | vlaur-hrep/Nemesis_analyst | 941.0 | 14.0K | entropy_an,crypto_alg,pe_meta,autoit_a3x |
| 22 | sanxiadaba/dsh-re | 937.0 | 19.5K | binary_ops,android_dex,crypto_alg,pe_meta |
| 23 | jcube3ai/raptor | 936.5 | 12.7K | crypto_alg,entropy_an,binary_ops,sig_scan |
| 24 | aniruddhaadak80/re | 918.5 | 75.4K | android_dex,sig_scan,firmware,crypto_alg |
| 25 | uloaeth/reverse-engineering-assistant | 914.5 | 21.1K | entropy_an,anti_debug,crypto_alg,binary_ops |

## 6. En zengin 25 repo — godmod2 imza yoğunluğu

| # | repo | kategori | yıldız | satır | vuruş |
|---|---|---|---|---|---|
| 1 | tonylu00/dnSpy | de4dot & .NET Deobfuscator | 0 | 3.1M | 161.4K |
| 2 | BiteFoo/UPX-Visual-Studio | UPX | 0 | 283.5K | 63.3K |
| 3 | ParkSnoopy/upx | UPX | 0 | 255.0K | 60.2K |
| 4 | upx/upx | UPX | 18052 | 257.0K | 59.9K |
| 5 | lucienlmy/upx | UPX | 0 | 257.0K | 59.9K |
| 6 | muhammadkadafikadafi61-jpg/upx | UPX | 0 | 248.6K | 59.5K |
| 7 | hellobertrand/upx | UPX | 0 | 248.6K | 59.5K |
| 8 | hdohdo12max-pixel/upx | UPX | 0 | 248.6K | 59.5K |
| 9 | ZSKYC/upx | UPX | 0 | 248.6K | 59.5K |
| 10 | mei8085/upx | UPX | 0 | 248.6K | 59.5K |
| 11 | tigerhi98/upx | UPX | 0 | 248.6K | 59.5K |
| 12 | jiangtao89/upx | UPX | 0 | 248.6K | 59.5K |
| 13 | CaffeeLake/upx | UPX | 0 | 248.6K | 59.5K |
| 14 | sthagen/upx-upx | UPX | 1 | 248.6K | 59.5K |
| 15 | dna2fork/upx | UPX | 0 | 248.6K | 59.5K |
| 16 | netliomax25-code/upx | UPX | 0 | 248.6K | 59.5K |
| 17 | chifmine/upx | UPX | 0 | 248.6K | 59.5K |
| 18 | upx/upx-copy | UPX | 0 | 248.6K | 59.5K |
| 19 | Shengcun-Scanner/upx | UPX | 0 | 248.6K | 59.5K |
| 20 | bennyzhou88/upx-win-arm64 | UPX | 0 | 248.6K | 59.5K |
| 21 | The-QwQ/upx | UPX | 0 | 248.6K | 59.5K |
| 22 | Rhythms-Unleashed/upx | UPX | 0 | 248.6K | 59.5K |
| 23 | djun/upx | UPX | 0 | 248.6K | 59.5K |
| 24 | mkocyigit/upx-gui | UPX | 0 | 250.0K | 59.5K |
| 25 | Mannix-3389/upx | UPX | 0 | 248.5K | 59.5K |

## 7. İndirme/analiz ölçümleri (HARDCORE_EAT)

- Kod baytı: 29.0G · İndirme: 81198.7 MB (codeload, 0 API puanı)