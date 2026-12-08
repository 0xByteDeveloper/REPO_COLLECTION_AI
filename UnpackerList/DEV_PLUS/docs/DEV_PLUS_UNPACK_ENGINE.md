# DEV_PLUS — UNPACK Motoru (teknik derinlik)

Bu belge `up_*` modüllerinin **nasıl** çalıştığını anlatır. Sonuç kanıtları
`docs/AVENGERS_GOD_MOD_SSS_TIER.md`'dedir.

## 1) up_algo — sıkıştırma çekirdeği

### NRV2B/D/E (UCL 1.03 birebir portu)
- Bit akışları: `8` (bb&0x7f), `le16` (bb&0xffff), `le32` (bc bit-sayacı)
- Eşleşme uzaklığı: `m_off` kodlaması (NRV2B: 2bit-aşamalı; D/E: `0xf0` büyük-delta)
- EOF işareti: `m_off == 0xffffffff`
- **Kritik ayrıntı**: bit-okuyucunun akım konumu (`ilen`) literal kopyalamanın
  konumuyla AYNI değişkendir (UCL makroları böyle); portta `size_t& ilen = gb.ilen`.

### LZMA1 (LZMA SDK semantiği)
- Olasılık düzeni: `[0]SpecPos(128) [128]IsRep0Long(256) [384]RepLen(512)
  [896]Len(512) [1408]IsMatch(256) [1664]Align(16) [1680]IsRep(+12×3)
  [1728]PosSlot(256) [1984]Literal(0x300<<(lc+lp))` — mutlak ofsetler SDK ile aynı
- Başlangıç **rep{1,1,1,1}** (SDK `DecodeToDic` state-init) ve olasılık init 1024
- `normalize()` **tek `if`** (while değil) — kanonik davranış
- Align ters-ağacı: `REV_BIT_CONST(1,2,4)` + `REV_BIT_LAST(8)` (bit=0 → `i-=8`)
- Bitiş işareti: `distance == 0xFFFFFFFF` (yalnız Align yolunda); UPX akışlarında
  işaret yok — hedef boyuta ulaşınca durur
- Oracle: `xz` (tüm akışlar işaretli üretir) — 200KB rastgele dahil bayt-özdeş

### DEFLATE — `tools/pipe/ziparc.hpp` (v4.0'dan devralındı)
### adler32 — zlib-uyumlu (`init=1`, mod 65521)
### UPX filtre kaldırıcıları — `filter_impl.cpp` tablosuyla birebir
(0x01-0x19 ct, 0x0a-0x1c sw, 0x24-0x26/0x36/0x46 cto, 0x49 ctok,
 0x80-0x87 ctojr, 0x90-0xb3 delta)

## 2) up_upx — "upx -d" eşdeğeri

### PE (32+64)
```
MZ → pe_offset → iobjs · isection (40B: ad8/vsize/vaddr/size/rawdataptr/_12/flags)
sec[0] "UPX"? → PackHeader ara (rawdataptr-64, 1024 pencere)
PackHeader (32B, v10+): 'UPX!' v f m l · u_adler c_adler · u_len c_len u_file ·
                        filter cto mru-1 · checksum(sum[4..30]%251)
sıkıştırılmış akış: rawdataptr-64+bufOffset+32, c_len bayt
obuf (u_len) → adler doğrulaması
extra_info (obuf+skip) → [oh sizeofIh][osection objs×40] → rebuild ekstrası:
    imports: [imdataOff][inamespos] (8B) — kayıtlar obuf+imdataOff:
      [nameOff(ibuf-göreli)][iat(rvamin-göreli)] + girdiler:
      0x01+ad\0 · 0xff+ord16 · 5B(ptr/0xfe) — sonlandırıcı 4×00
    relocs: [orig_crelocs][big] — unoptimizeReloc delta çözümü +
      bswap-involution (BE→LE) + değer yaması (+imagebase+rvamin) +
      .reloc sayfa blokları (4B hizalı, IGNORE padding)
    exports: UPX2'den Export::convert → build (addrtable/nameptr/ordinal/ename)
unfilter: obuf[codebase-rvamin, codesize) addvalue=codebase-rvamin
çıktı: DOS bölgesi (packed'tan) + oh + osection + hizalı bölüm verileri + overlay
```
- `iatoffs = rd32(p+4) + rvamin` (kayıt bölüm-göreli saklanır)
- IAT girdi genişliği LEXX: 4B (PE32) / 8B (PE32+)
- oh düzeltmeleri: DEBUG/IAT/BOUND ddir sıfırlama (upx -d ile hizalı),
  SizeOfHeaders=ALIGN(pe+ih+sec×40, filealign), Checksum=0

### ELF (32+64, LE/BE)
```
kuyruk (2×4096+2×36+1) sondan geri: sıfırları atla → PackHeader ara
overlayOffset = le32(PackHeader+32)
l_info@ov-12 ('UPX!' · lsize v f) → szb_info 12|8
p_info@ov (orig_file_size, blocksize; 273× dosya boyutu tavanı)
1. blok = Ehdr+Phdrs → doğrulama (type/machine/ehsize/ident[0..7])
PT_LOAD'lar: unpackExtent (b_info zinciri, blok-başına b_ftid/b_cto8 filtresi,
                degismez bloklar sz_cpr==sz_unc)
boşluklar: find_LOAD_gap (bir sonraki PT_LOAD veya orig_file_size'a kadar)
EOF doğrulaması: sz_unc=0 ∧ sz_cpr=='UPX!'
```

## 3) up_formats
- **PyInstaller**: MEI cookie sondan geriye; klasik LE-24 ve 6.x BE-88
  (`!8sIIII64s`) birlikte denenir; TOC `!IIIIBc` (BE) veya LE; zlib tam akışı
  (RFC1950 başlık/adler sıyırarak) veya raw; `s`/`m` girdileri .pyc adlandırılır.
- **asar**: `u32 BE headerSize · u32 BE jsonSize · JSON(4B hizalı)` + veri;
  JSON'dan `ad":{ "offset":"N","size":"M"` taranır; veri `headerSize`'dan başlar.
- **wxapkg**: `0xBE · 4B BE · indexLen BE · dataLen BE` + index
  (`dosya sayısı BE`, ardından ad/ofset/boyut BE'ler) + veri + `0xED`.

## 4) up_engine — planlayıcı
- Aile eşleme: v5.0 SssMatch adı → 24 DEEP ailesi anahtarı
- Graf: `knowledge/unpack_graphs.inc` (gen_knowledge.py ÜRETİR; kb2 hasadından
  satır kanıtı seçimi: `o:1` sıra bildirimleri öncelikli)
- Envanter: `knowledge/tool_inventory.inc` — aile/rol eşleşmesi + her kayıt
  provenance'lı
- Statik öncelik: UPX → PyInstaller → wxapkg → asar; hepsi başarısızsa
  plan + envanter raporu

## 5) Sınırlar (dürüst liste)
- PE **rsrc** tabloları: rebuildResources portu henüz yok — envanter
  yönlendirmeli (upx -d ile aynı ~16 baytlık sapma; EXE akışı tam eşleşir)
- `--exact` PE modu: upx 4.2.4 bu biçimi reddediyor (CantPackException) —
  kod yolu hazır ama teyit edilemiyor
- Themida/VMP/ConfuserEx vb.: **statik yol yok** (bu doğru bilgi) — çıktı:
  satır-kanıtlı plan + envanter
