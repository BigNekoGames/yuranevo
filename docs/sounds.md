# 音色一覧 · 352音色

名前から探すには `lac sounds 笛` または `lac sounds wind` を使います。1つ聴くなら `lac audition ney -o sample.wav`。楽器名は合成で目指した響きの目安です。

| 種類 | 楽譜の指定例 |
|---|---|
| 固定楽器 | `"instrument":"ney"` |
| シンセ | `"instrument":"synth","patch":"blue_neon"` |
| 打楽器 | `"instrument":"udu"`、音高は `"x"` |

番号は外部 MIDI 向けの標準出力先です。有音程楽器はプログラム番号（0始まり）、打楽器はチャンネル10のキーです。複数の音色が同じ番号を使う場合があります。読み戻した音色を確認してください。[MIDI の扱い](compose.md)も参照してください。

音符ごとの対応項目は `lac catalog` の `instruments[].expression` にあります。シンセは共通で `synth` の項目を使います。[演奏表現](expression.md) · [パッチ編集](synth.md)

## 固定の有音程楽器 · 160

### 鍵盤 · keys · 20

| 音色 | ID | MIDI |
|---|---|---:|
| ピアノ | `piano` | 0 |
| フェルトピアノ | `felt` | 0 |
| エレピ | `tines` | 4 |
| オルガン | `organ` | 16 |
| チェンバロ | `harpsichord` | 6 |
| ブライトグランド | `bright_grand` | 1 |
| エレクトリックグランド | `electric_grand` | 2 |
| ホンキートンクピアノ | `saloon_piano` | 3 |
| リード式エレピ | `reed_piano` | 5 |
| クラビネット | `clavinet` | 7 |
| クラヴィコード | `clavichord` | 7 |
| パーカッションオルガン | `percussion_organ` | 17 |
| ロックオルガン | `rock_organ` | 18 |
| パイプオルガン | `pipe_organ` | 19 |
| ポルタティーフ | `portative` | 19 |
| フルート管 | `flute_stop` | 19 |
| シアターオルガン | `theatre_organ` | 18 |
| ソウルオルガン | `drawbar_soul` | 16 |
| 人声リード管 | `vox_humana` | 20 |
| うなりの弦楽器管 | `celeste_stop` | 19 |

### 打鍵・打弦 · mallet · 26

| 音色 | ID | MIDI |
|---|---|---:|
| ビブラフォン | `vibes` | 11 |
| マリンバ | `marimba` | 12 |
| チェレスタ | `celesta` | 8 |
| カリンバ | `kalimba` | 10 |
| ボナン | `bonang` | 14 |
| サントゥール | `santur` | 15 |
| グロッケン | `glockenspiel` | 9 |
| オルゴール | `music_box` | 10 |
| シロフォン | `xylophone` | 13 |
| チューブラーベル | `tubular_bell` | 14 |
| ティンパニ | `timpani` | 47 |
| アゴゴ | `agogo` | 113 |
| スティールパン | `steel_pan` | 114 |
| 梵鐘 | `temple_bell` | 112 |
| シンギングボウル | `singing_bowl` | 14 |
| グンデル | `gender` | 14 |
| バラフォン | `balafon` | 12 |
| ラナート | `ranat` | 13 |
| サロン | `saron` | 14 |
| グラスハープ | `glass_harp` | 98 |
| ハンドパン | `handpan` | 114 |
| スリットドラム | `log_drum` | 115 |
| 揚琴 | `yangqin` | 15 |
| キム | `khim` | 15 |
| ツィンバロン | `cimbalom` | 15 |
| クリンタン | `kulintang` | 14 |

### 撥弦 · plucked · 41

| 音色 | ID | MIDI |
|---|---|---:|
| ナイロンギター | `nylon` | 24 |
| ハープ | `harp` | 46 |
| ウッドベース | `upright` | 32 |
| ピチカート | `pizzicato` | 45 |
| 箏 | `koto` | 107 |
| ウード | `oud` | 24 |
| シタール | `sitar` | 104 |
| リュート | `lute` | 24 |
| リラ | `lyre` | 46 |
| 三味線 | `shamisen` | 106 |
| コラ | `kora` | 46 |
| スチール弦ギター | `steel_guitar` | 25 |
| ジャズギター | `jazz_guitar` | 26 |
| クリーンギター | `clean_guitar` | 27 |
| パームミュート | `muted_guitar` | 28 |
| オーバードライブ | `drive_guitar` | 29 |
| ファズギター | `fuzz_guitar` | 30 |
| ハーモニクス | `pinch_harmonic` | 31 |
| バンジョー | `banjo` | 105 |
| マンドリン | `mandolin` | 25 |
| ウクレレ | `ukulele` | 24 |
| 12弦ギター | `twelve_string` | 25 |
| ブズーキ | `bouzouki` | 25 |
| 琵琶 | `pipa` | 105 |
| 古箏 | `guzheng` | 107 |
| ヴィーナ | `veena` | 104 |
| チャランゴ | `charango` | 24 |
| バラライカ | `balalaika` | 105 |
| カーヌーン | `qanun` | 15 |
| 琵琶（日本） | `biwa` | 105 |
| 三線 | `sanshin` | 106 |
| 古琴 | `guqin` | 107 |
| 阮 | `ruan` | 24 |
| サロード | `sarod` | 104 |
| タンプーラ | `tanpura` | 104 |
| テオルボ | `theorbo` | 24 |
| ビウエラ | `vihuela` | 24 |
| バーラマ | `baglama` | 25 |
| ンゴニ | `ngoni` | 105 |
| ヴァリハ | `valiha` | 46 |
| カンテレ | `kantele` | 46 |

### 弓弦 · bowed · 17

| 音色 | ID | MIDI |
|---|---|---:|
| 弦楽合奏 | `strings` | 48 |
| チェロ | `cello` | 42 |
| 二胡 | `erhu` | 110 |
| ヴィオラ・ダ・ガンバ | `gamba` | 42 |
| ヴァイオリン | `violin` | 40 |
| ヴィオラ | `viola` | 41 |
| コントラバス | `contrabass` | 43 |
| 弦のトレモロ | `tremolo_strings` | 44 |
| 弱音器付き弦 | `muted_strings` | 49 |
| 室内弦楽 | `chamber_strings` | 48 |
| ハーディングフェーレ | `hardanger` | 40 |
| 馬頭琴 | `morin_khuur` | 42 |
| 胡弓 | `kokyu` | 110 |
| カマンチェ | `kamancheh` | 110 |
| サーランギー | `sarangi` | 110 |
| ニッケルハルパ | `nyckelharpa` | 40 |
| レベック | `rebec` | 40 |

### 管・リード · wind · 44

| 音色 | ID | MIDI |
|---|---|---:|
| フルート | `flute` | 73 |
| クラリネット | `clarinet` | 71 |
| ブラス | `brass` | 60 |
| 竹笛 | `bamboo` | 77 |
| パンパイプ | `panpipe` | 75 |
| ドゥドゥク | `duduk` | 68 |
| ネイ | `ney` | 77 |
| 笙 | `sho` | 22 |
| オカリナ | `ocarina` | 79 |
| ソプラノサックス | `soprano_sax` | 64 |
| アルトサックス | `alto_sax` | 65 |
| テナーサックス | `tenor_sax` | 66 |
| バリトンサックス | `baritone_sax` | 67 |
| オーボエ | `oboe` | 68 |
| イングリッシュホルン | `english_horn` | 69 |
| ファゴット | `bassoon` | 70 |
| バスクラリネット | `bass_clarinet` | 71 |
| トランペット | `trumpet` | 56 |
| トロンボーン | `trombone` | 57 |
| チューバ | `tuba` | 58 |
| ミュートトランペット | `muted_trumpet` | 59 |
| ホルン | `horn` | 60 |
| ブラスセクション | `brass_section` | 61 |
| ピッコロ | `piccolo` | 72 |
| リコーダー | `recorder` | 74 |
| 尺八 | `shakuhachi` | 77 |
| ティンホイッスル | `tin_whistle` | 78 |
| バーンスリー | `bansuri` | 73 |
| 簫 | `xiao` | 75 |
| フルス | `hulusi` | 111 |
| アコーディオン | `accordion` | 21 |
| ハーモニカ | `harmonica` | 22 |
| バンドネオン | `bandoneon` | 23 |
| ハルモニウム | `harmonium` | 20 |
| 篳篥 | `hichiriki` | 68 |
| 龍笛 | `ryuteki` | 73 |
| 笛子 | `dizi` | 73 |
| 嗩吶 | `suona` | 68 |
| ケーン | `khaen` | 20 |
| ケーナ | `quena` | 77 |
| シャハナーイー | `shehnai` | 69 |
| ズルナ | `zurna` | 68 |
| ショーム | `shawm` | 69 |
| クルムホルン | `crumhorn` | 70 |

### 電子音 · synth · 4

| 音色 | ID | MIDI |
|---|---|---:|
| ソフトパッド | `pad` | 89 |
| リード | `lead` | 81 |
| パルス | `pulse` | 80 |
| サブベース | `sub` | 38 |

### 合成声 · voice · 3

| 音色 | ID | MIDI |
|---|---|---:|
| 合成声・独唱 | `vox_solo` | 53 |
| 合成声・息声 | `vox_air` | 54 |
| 合成声・機械声 | `vox_machine` | 85 |

### ベース · bass · 5

| 音色 | ID | MIDI |
|---|---|---:|
| 指弾きベース | `round_bass` | 33 |
| ピックベース | `pick_bass` | 34 |
| フレットレスベース | `fretless` | 35 |
| スラップベース | `slap_bass` | 36 |
| プル奏法ベース | `pop_bass` | 37 |

## 編集できるシンセ · 128

### 質感 · texture · 10

| 音色 | ID | MIDI |
|---|---|---:|
| 深海 | `abyss` | 101 |
| オーロラ | `aurora` | 81 |
| 遅い反射 | `long_echo` | 102 |
| 雲母 | `mica` | 99 |
| 霧 | `mist` | 81 |
| 極光の弧 | `northern_arc` | 103 |
| 葦の塵 | `reed_dust` | 97 |
| 残像 | `spirits` | 101 |
| 星図 | `star_map` | 103 |
| 日の出 | `sunrise` | 100 |

### ベース · bass · 12

| 音色 | ID | MIDI |
|---|---|---:|
| アシッドベース | `acid_line` | 38 |
| 丸いベース | `bass_round` | 81 |
| 硬いベース | `bass_wire` | 81 |
| 弓のサブベース | `bowed_sub` | 39 |
| キューブファズ | `fuzz_cube` | 39 |
| 花崗岩ベース | `granite` | 38 |
| 忍び足ベース | `hush_bass` | 33 |
| ピストンベース | `piston` | 38 |
| 潜航パルス | `pulse_diver` | 39 |
| ゴムのベース | `rubber` | 39 |
| 二層ベース | `two_floors` | 87 |
| フレットのうねり | `wire_fret` | 35 |

### 合唱 · choir · 9

| 音色 | ID | MIDI |
|---|---|---:|
| アの合唱 | `ah_chorus` | 52 |
| 合唱パッド | `choir` | 81 |
| エの光沢 | `crystal_eh` | 54 |
| イの二重唱 | `ee_duo` | 53 |
| 洞窟の合唱 | `hollow_prayer` | 52 |
| ウの余韻 | `oo_cloud` | 54 |
| 電波の歌声 | `radio_mouth` | 85 |
| ロボットの呼び声 | `robot_call` | 85 |
| オのハミング | `velvet_oh` | 91 |

### 環境音 · scene · 9

| 音色 | ID | MIDI |
|---|---|---:|
| 息の流れ | `air_stream` | 121 |
| 波打ち際 | `breakers` | 122 |
| 呼出しベル | `call_signal` | 124 |
| 横風 | `crosswind` | 101 |
| 衝撃 | `impact` | 127 |
| 拍手の渦 | `ovation` | 126 |
| 雨の幕 | `rain_veil` | 96 |
| 回転翼 | `rotor` | 125 |
| 小鳥の声 | `sunbird` | 123 |

### パッド · pad · 11

| 音色 | ID | MIDI |
|---|---|---:|
| 琥珀パッド | `amber` | 89 |
| 大地のパッド | `atlas_pad` | 81 |
| 聖堂パッド | `cathedral` | 91 |
| 朝霧パッド | `dawn_mist` | 88 |
| 長弓パッド | `long_bow` | 92 |
| 干潮パッド | `low_tide` | 89 |
| 花弁パッド | `petal` | 93 |
| ポリシンセの雲 | `poly_cloud` | 90 |
| 鉱石パッド | `shard` | 94 |
| スイープパッド | `slow_sweep` | 95 |
| ベロアパッド | `velour` | 91 |

### プラック · pluck · 9

| 音色 | ID | MIDI |
|---|---|---:|
| 竹のしずく | `bamboo_pop` | 12 |
| 電子バンジョー | `banjo_bit` | 105 |
| 結び目 | `knot` | 24 |
| 紙のハープ | `paper_harp` | 46 |
| 弾むリード | `reed_snap` | 7 |
| 銀の撥弦 | `silver_string` | 26 |
| 柔らかな撥弦 | `soft_pluck` | 81 |
| 螺旋プラック | `spiral` | 98 |
| 蝋のプラック | `wax` | 45 |

### リズム変調 · motion · 10

| 音色 | ID | MIDI |
|---|---|---:|
| 灯台 | `beacon` | 88 |
| 時計仕掛け | `clockwork` | 81 |
| 落下ゲート | `drop_gate` | 39 |
| 五つの灯 | `five_lights` | 97 |
| リレーゲート | `relay_gate` | 96 |
| 揺れる振り子 | `rubato` | 94 |
| 火花の格子 | `spark_grid` | 99 |
| トレモロ | `tremolo` | 81 |
| 三連ステップ | `triplet_steps` | 90 |
| 水車 | `waterwheel` | 95 |

### リード · lead · 15

| 音色 | ID | MIDI |
|---|---|---:|
| ビットリード | `bit_lead` | 81 |
| 噛みつくリード | `bite` | 84 |
| 青いネオン | `blue_neon` | 81 |
| 電子の笛 | `chip_flute` | 80 |
| コイルリード | `coil` | 83 |
| 銅のスライド | `copper_slide` | 62 |
| エッジシンク | `edge_sync` | 84 |
| 初期パッチ | `init` | 81 |
| 夜の口笛 | `night_whistle` | 76 |
| 並行五度 | `paired_fifths` | 86 |
| 光のリード | `reed_laser` | 82 |
| リボンリード | `ribbon` | 81 |
| 空のパイプ | `sky_pipe` | 82 |
| 低音付きリード | `split_keys` | 87 |
| 薄氷リード | `thin_ice` | 83 |

### アンサンブル · ensemble · 9

| 音色 | ID | MIDI |
|---|---|---:|
| ブラススタブ | `brass_stab` | 81 |
| 室内楽パッド | `chamber_air` | 49 |
| 凍った弦楽団 | `frozen_viol` | 51 |
| 一斉ヒット | `hit_section` | 55 |
| 灯台のラッパ | `lighthouse` | 63 |
| 夕暮れホーン | `mellow_horns` | 63 |
| 鋸波ストリングス | `saw_strings` | 50 |
| 陽光ブラス | `sun_brass` | 62 |
| 電線合奏 | `wire_section` | 50 |

### ベル · bell · 9

| 音色 | ID | MIDI |
|---|---|---:|
| 鐘楼 | `carillon` | 14 |
| FMグラス | `fm_glass` | 81 |
| 金箔 | `foil` | 99 |
| 朝のチャイム | `morning_chime` | 14 |
| 夜の渡し船 | `night_ferry` | 11 |
| 古銅 | `old_copper` | 14 |
| 画素の鐘 | `pixel_bell` | 9 |
| 星くず | `stardust` | 10 |
| グラスの縁 | `wine_glass` | 98 |

### 伝統楽器風 · folk · 8

| 音色 | ID | MIDI |
|---|---|---:|
| 二本の葦笛 | `double_pipe` | 111 |
| 電子バグパイプ | `drone_bag` | 109 |
| 砂丘の角笛 | `dune_horn` | 69 |
| 響きの鉢 | `echo_bowl` | 114 |
| 電子リュート | `paper_lute` | 24 |
| 潮風の笛 | `salt_flute` | 77 |
| 電子ツィター | `sun_zither` | 107 |
| 電子親指ピアノ | `wire_thumb` | 108 |

### 鍵盤 · keys · 9

| 音色 | ID | MIDI |
|---|---|---:|
| FM鍵盤 | `fm_keys` | 81 |
| 氷のオルガン | `glass_organ` | 17 |
| 磁器の鍵盤 | `porcelain` | 4 |
| ラジオエレピ | `radio_tines` | 4 |
| 川面の鍵盤 | `river_keys` | 4 |
| 歯切れのよい鍵盤 | `snap_clav` | 7 |
| 箱庭オルガン | `toy_cabinet` | 20 |
| ビロードエレピ | `velvet_ep` | 5 |
| 古いテープ鍵盤 | `worn_tape` | 5 |

### 効果音 · effect · 8

| 音色 | ID | MIDI |
|---|---|---:|
| 弦のこすれ | `fret_scrape` | 120 |
| 逆巻く金属 | `inverse_metal` | 119 |
| 電子大太鼓 | `pulse_taiko` | 116 |
| 光線 | `ray` | 103 |
| 機械のクリック | `relay_click` | 115 |
| 弾む電子タム | `rubber_tom` | 117 |
| 合成ドラム | `synth_drum` | 118 |
| 水滴 | `water_drop` | 96 |

## 打楽器 · 64

| 音色 | ID | MIDI |
|---|---|---:|
| キック | `kick` | 36 |
| スネア | `snare` | 38 |
| ハイハット | `hat` | 42 |
| オープンハット | `open_hat` | 46 |
| シェイカー | `shaker` | 82 |
| リム | `rim` | 37 |
| クラップ | `clap` | 39 |
| ライド | `ride` | 51 |
| タム | `tom` | 45 |
| ブラシ | `brush` | 40 |
| 太鼓 | `taiko` | 41 |
| タブラ | `tabla` | 60 |
| フレームドラム | `frame_drum` | 64 |
| ウドゥ | `udu` | 64 |
| ダルブッカ | `darbuka` | 60 |
| バスドラム | `concert_kick` | 35 |
| フロアタム | `floor_tom` | 43 |
| ペダルハット | `pedal_hat` | 44 |
| ミッドタム | `mid_tom` | 47 |
| ラックタム | `rack_tom` | 48 |
| クラッシュ | `crash` | 49 |
| ハイタム | `high_tom` | 50 |
| チャイナシンバル | `china` | 52 |
| ライドベル | `ride_bell` | 53 |
| タンバリン | `tambourine` | 54 |
| スプラッシュ | `splash` | 55 |
| カウベル | `cowbell` | 56 |
| ダーククラッシュ | `dark_crash` | 57 |
| ヴィブラスラップ | `vibraslap` | 58 |
| フラットライド | `flat_ride` | 59 |
| 低音ボンゴ | `low_bongo` | 61 |
| ミュートコンガ | `mute_conga` | 62 |
| オープンコンガ | `open_conga` | 63 |
| 高音ティンバレス | `high_timbale` | 65 |
| 低音ティンバレス | `low_timbale` | 66 |
| 高音アゴゴ | `agogo_high` | 67 |
| 低音アゴゴ | `agogo_low` | 68 |
| カバサ | `cabasa` | 69 |
| マラカス | `maracas` | 70 |
| 短いホイッスル | `whistle_short` | 71 |
| 長いホイッスル | `whistle_long` | 72 |
| ギロ・ショート | `guiro_short` | 73 |
| ギロ・ロング | `guiro_long` | 74 |
| クラベス | `claves` | 75 |
| 高音ウッドブロック | `wood_high` | 76 |
| 低音ウッドブロック | `wood_low` | 77 |
| クイーカ・ミュート | `cuica_mute` | 78 |
| クイーカ・オープン | `cuica_open` | 79 |
| トライアングル・ミュート | `triangle_mute` | 80 |
| トライアングル・オープン | `triangle_open` | 81 |
| 電子スネア | `electro_snare` | 40 |
| ロータム | `deep_tom` | 41 |
| 高音ボンゴ | `high_bongo` | 60 |
| 低音コンガ | `low_conga` | 64 |
| サブキック | `sub_kick` | 36 |
| アナログスネア | `analog_snare` | 38 |
| メタルハット | `metal_hat` | 42 |
| デジタルクリック | `glitch_tick` | 37 |
| スルド | `surdo` | 35 |
| リク | `riq` | 54 |
| ジャンベ | `djembe` | 63 |
| タパン | `tapan` | 41 |
| カスタネット | `castanets` | 85 |
| カホン | `cajon` | 38 |
