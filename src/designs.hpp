#pragma once

// Hand-voiced oscillator pairs. The section selects the envelope and modulation
// wiring in factory.cpp. A silent second oscillator still drives FM and ring.
// Times are seconds, except Motion where 'time' is the LFO period in beats.
namespace lac::factory {
enum Section {
    Keys,
    Bass,
    Lead,
    Pad,
    Pluck,
    Motion,
    Bell,
    Choir,
    Ensemble,
    Folk,
    Texture,
    Effect,
    Scene
};
struct Design {
    Section section;
    const char *name, *label;
    int program;
    const char *wave, *target, *modulator;
    double semitones, mix, fm, ring, cutoff, sweep, time;
};

// clang-format off
inline constexpr Design designs[] = {
    // Section    Name                     Japanese name       GM    A          B           osc 2       semi   mix    FM   ring    Hz    oct   time
    {Keys,     "porcelain",      "磁器の鍵盤",       4, "sine",     "chime",   "sine",       28.2, .02, .04, .18, 4100,  1.3, 1.4},
    {Keys,     "worn_tape",      "古いテープ鍵盤",   5, "arc",      "reed",    "hollow",    -.12, .57, .2,  .02, 1340,  1.8, .67},
    {Keys,     "glass_organ",    "氷のオルガン",     17,"drawbar",  "comb",    "sine",        19, .46, .16, .04, 2450,   .3, 2.8},
    {Keys,     "snap_clav",      "歯切れのよい鍵盤", 7, "pulse",    "spike",   "arc",         12, .26, .28, .34,  750,  3.9, .22},
    {Keys,     "river_keys",     "川面の鍵盤",       4, "hollow",   "bell",    "triangle",     7, .12, .07, .05, 3020,  1.4, 1.9},
    {Keys,     "velvet_ep",      "ビロードエレピ",   5, "sine",     "arc",     "triangle",    12, .03, .15, .01,  920,  1.7, .84},
    {Keys,     "toy_cabinet",    "箱庭オルガン",     20,"nasal",    "octaves", "pulse",        0, .27, .36, .09, 2080,  -.5, .48},
    {Keys,     "radio_tines",    "ラジオエレピ",     4, "octaves",  "saw",     "sine",      31.4, .03, .14, .34, 1590,  2.2, .72},

    {Bass,     "rubber",         "ゴムのベース",    39, "triangle", "pulse",   "saw",        12, .26, .14, .09,  235,   4, .24},
    {Bass,     "acid_line",      "アシッドベース",  38, "saw",      "pulse",   "pulse",       0, .20, .05, .02,  520, 3.3, .15},
    {Bass,     "bowed_sub",      "弓のサブベース",  39, "arc",      "drawbar", "sine",      -12, .85, .08, .04,  285, .52, .83},
    {Bass,     "piston",         "ピストンベース",  38, "spike",    "reed",    "fifth",      19, .13, .50, .53,  640, 2.1, .11},
    {Bass,     "pulse_diver",    "潜航パルス",      39, "pulse",    "hollow",  "sine",       -5, .16, .44, .31,  345, 1.3, .42},
    {Bass,     "granite",        "花崗岩ベース",    38, "comb",     "spike",   "saw",       .15, .67, .13, .19, 1000,  .7, .65},
    {Bass,     "hush_bass",      "忍び足ベース",    33, "sine",     "hollow",  "arc",        24, .04, .03, .03,  340,  .9, .12},
    {Bass,     "wire_fret",      "フレットのうねり",35, "sine",     "reed",    "octaves",    12, .02, .19, .11, 1120,   2, .38},
    {Bass,     "fuzz_cube",      "キューブファズ",  39, "reed",     "formant", "comb",    -12.1, .46, .41, .52, 1860,  .7, .82},
    {Bass,     "two_floors",     "二層ベース",      87, "arc",      "octaves", "saw",        12, .55, .07, .04,  760, 2.5, .36},

    {Lead,     "night_whistle",  "夜の口笛",        76, "sine",     "arc",     "hollow",      12, .03,  .03, .00, 2400, -.4, .22},
    {Lead,     "reed_laser",     "光のリード",      82, "reed",     "spike",   "sine",         7, .09,  .78, .17, 3400, 1.8, .16},
    {Lead,     "edge_sync",      "エッジシンク",    84, "comb",     "saw",     "pulse",       12, .26,  .23, .57, 2070, 1.8, .13},
    {Lead,     "sky_pipe",       "空のパイプ",      82, "drawbar",  "hollow",  "arc",         24, .08,  .12, .06, 1640,  .4, .73},
    {Lead,     "bite",           "噛みつくリード",  84, "pulse",    "nasal",   "spike",      .08, .47,  .36, .48, 2800, 1.1, .35},
    {Lead,     "coil",           "コイルリード",    83, "nasal",    "reed",    "saw",        -12, .32,  .19, .08, 1740, 2.3, .19},
    {Lead,     "paired_fifths",  "並行五度",        86, "saw",      "fifth",   "saw",       7.02, .81,  .00, .02, 2450, 1.6, .34},
    {Lead,     "chip_flute",     "電子の笛",        80, "pulse",    "triangle","hollow",      19, .07,  .02, .10, 4500,  .2, .27},
    {Lead,     "blue_neon",      "青いネオン",      81, "saw",      "octaves", "sine",      -.13, .65,  .82, .01, 1250, 1.1, .49},
    {Lead,     "copper_slide",   "銅のスライド",    62, "arc",      "nasal",   "sine",        12, .33, 1.06, .13, 1600, -.8, .52},
    {Lead,     "thin_ice",       "薄氷リード",      83, "chime",    "comb",    "sine",      19.2, .12,  .18, .23, 5260,  .3, .35},
    {Lead,     "split_keys",     "低音付きリード",  87, "triangle", "reed",    "pulse",      -12, .69,  .27, .15, 1650, 2.9, .24},

    {Pad,      "dawn_mist",      "朝霧パッド",      88, "bell",     "octaves", "sine",        12, .14, .13, .12, 2700, -1.6, .21},
    {Pad,      "amber",          "琥珀パッド",      89, "triangle", "saw",     "arc",        -12, .29, .17, .04,  940,    1, .61},
    {Pad,      "poly_cloud",     "ポリシンセの雲",  90, "pulse",    "saw",     "saw",       -.12, .77, .00, .01, 1850,  1.5, .28},
    {Pad,      "velour",         "ベロアパッド",    91, "formant",  "hollow",  "nasal",      .11, .42, .24, .08, 1430,   .2, .52},
    {Pad,      "long_bow",       "長弓パッド",      92, "comb",     "reed",    "triangle",     7, .14, .41, .14, 2340,  1.4, .82},
    {Pad,      "petal",          "花弁パッド",      93, "hollow",   "chime",   "fifth",       12, .43, .09, .13, 1380,  1.8, .43},
    {Pad,      "shard",          "鉱石パッド",      94, "chime",    "spike",   "sine",     31.08, .22, .58, .37, 6900, -1.2, .66},
    {Pad,      "slow_sweep",     "スイープパッド",  95, "spike",    "pulse",   "octaves",    -12, .29, .13, .20,  660,  3.1, .37},
    {Pad,      "low_tide",       "干潮パッド",      89, "arc",      "drawbar", "hollow",      -5, .38, .57, .05, 1370,  -.8, .85},
    {Pad,      "cathedral",      "聖堂パッド",      91, "drawbar",  "fifth",   "reed",        19, .36, .03, .37, 1710,  1.2, .68},

    // Section    Name                     Japanese name       GM    A          B           osc 2       semi   mix    FM   ring    Hz    oct   time
    {Pluck,    "silver_string",  "銀の撥弦",        26,"arc",      "spike",   "sine",      23.95, .16, .26, .06, 2050, 2.1, .53},
    {Pluck,    "paper_harp",     "紙のハープ",      46,"hollow",   "comb",    "triangle",     7, .04, .13, .21, 1350, 1.5, .68},
    {Pluck,    "wax",            "蝋のプラック",    45,"pulse",    "saw",     "drawbar",    -12, .37, .24, .11,  740, 3.3, .34},
    {Pluck,    "bamboo_pop",     "竹のしずく",      12,"sine",     "bell",    "sine",        31, .01, .09, .15, 3180, 1.4, .26},
    {Pluck,    "banjo_bit",      "電子バンジョー", 105,"nasal",    "octaves", "pulse",       12, .20, .11, .41, 2470,  .8, .29},
    {Pluck,    "spiral",         "螺旋プラック",    98,"chime",    "hollow",  "arc",       19.1, .46, .67, .26, 3150, 2.4, .93},
    {Pluck,    "reed_snap",      "弾むリード",       7,"reed",     "pulse",   "comb",        24, .29, .20, .09,  985, 3.4, .20},
    {Pluck,    "knot",           "結び目",          24,"triangle", "fifth",   "formant",    .13, .25, .31, .37, 1080, 2.5, .44},

    {Motion,   "relay_gate",     "リレーゲート",    96,"pulse",    "comb",    "triangle",    -12, .55, .11, .04, 1500,  .5, .25},
    {Motion,   "waterwheel",     "水車",            95,"octaves",  "chime",   "arc",          7, .16, .32, .43,  810, 1.3, .75},
    {Motion,   "triplet_steps",  "三連ステップ",    90,"saw",      "nasal",   "hollow",    12.1, .48, .07, .14, 1220, 1.1, 1./3},
    {Motion,   "beacon",         "灯台",            88,"sine",     "drawbar", "sine",         19, .18, .21, .12, 3300, -.6, 2},
    {Motion,   "spark_grid",     "火花の格子",      99,"comb",     "bell",    "spike",        24, .09, .52, .67, 4100,  .8, .125},
    {Motion,   "rubato",         "揺れる振り子",    94,"formant",  "arc",     "reed",        -5, .14, .43, .06, 1120, 2.1, 1.5},
    {Motion,   "drop_gate",      "落下ゲート",      39,"spike",    "pulse",   "sine",        -12, .89, .19, .25,  530,   2, .5},
    {Motion,   "five_lights",    "五つの灯",        97,"fifth",    "saw",     "chime",      -.3, .23, .08, .54, 2070,  .4, 1.25},

    {Bell,     "morning_chime",  "朝のチャイム",    14,"sine",     "bell",    "sine",      19.44, .21, .28, .36, 4500, 1.1, 2.6},
    {Bell,     "wine_glass",     "グラスの縁",      98,"sine",     "arc",     "sine",      17.68, .02, .05, .12, 7340,  .6, 1.4},
    {Bell,     "old_copper",     "古銅",            14,"bell",     "nasal",   "arc",        9.39, .14, .31, .59, 2300, 1.3, 2.9},
    {Bell,     "stardust",       "星くず",          10,"hollow",   "chime",   "sine",      35.81, .31, .26, .15, 5540, 1.6, .82},
    {Bell,     "carillon",       "鐘楼",            14,"drawbar",  "fifth",   "triangle",  14.45, .08, .24, .43, 4400,  .8, 3.6},
    {Bell,     "foil",           "金箔",            99,"chime",    "spike",   "octaves",    26.3, .28, .85, .68, 8100,  .2, 1.3},
    {Bell,     "night_ferry",    "夜の渡し船",      11,"triangle", "hollow",  "sine",      -4.86, .32, .13, .20, 1700,  .6, 2.2},
    {Bell,     "pixel_bell",     "画素の鐘",         9,"octaves",  "comb",    "pulse",     21.63, .17, .44, .17, 3510, 2.1, .56},

    {Choir,    "ah_chorus",      "アの合唱",        52,"saw",      "formant", "arc",       12.04, .16, .07, .12, 1030,  .2, .24},
    {Choir,    "ee_duo",         "イの二重唱",      53,"reed",     "comb",    "saw",        -.1, .65, .09, .03, 1210, -.1, .12},
    {Choir,    "oo_cloud",       "ウの余韻",        54,"hollow",   "pulse",   "triangle",    -12, .38, .17, .04,  850,  .4, .52},
    {Choir,    "robot_call",     "ロボットの呼び声",85,"spike",    "fifth",   "sine",       4.26, .18, .56, .54, 1260,  .7, .03},
    {Choir,    "velvet_oh",      "オのハミング",    91,"drawbar",  "nasal",   "arc",         -5, .22, .26, .08,  965, -.3, .18},
    {Choir,    "hollow_prayer",  "洞窟の合唱",      52,"pulse",    "saw",     "hollow",       7, .38, .05, .11,  745,  .3, .47},
    {Choir,    "crystal_eh",     "エの光沢",        54,"nasal",    "bell",    "sine",      27.21, .10, .42, .33, 1220,  .2, .33},
    {Choir,    "radio_mouth",    "電波の歌声",      85,"comb",     "octaves", "formant",      0, .32, .61, .19, 1450, -.5, .07},

    {Ensemble, "saw_strings",    "鋸波ストリングス",50,"saw",      "comb",    "triangle",   12.1, .46, .05, .09, 2340, 1.2, .16},
    {Ensemble, "frozen_viol",    "凍った弦楽団",    51,"reed",     "chime",   "hollow",     -.15, .57, .08, .19, 4100,  .6, .38},
    {Ensemble, "hit_section",    "一斉ヒット",      55,"spike",    "saw",     "nasal",       -12, .71, .21, .27, 1910, 2.3, .008},
    {Ensemble, "sun_brass",      "陽光ブラス",      62,"saw",      "drawbar", "saw",        .14, .63, .16, .03, 1100, 2.5, .047},
    {Ensemble, "mellow_horns",   "夕暮れホーン",    63,"arc",      "fifth",   "pulse",      -12, .28, .18, .20,  995, 1.4, .12},
    {Ensemble, "chamber_air",    "室内楽パッド",    49,"triangle", "formant", "comb",        19, .19, .06, .11, 2600,  .3, .21},
    {Ensemble, "lighthouse",     "灯台のラッパ",    63,"pulse",    "reed",    "saw",          7, .27, .37, .41, 1900, -.8, .09},
    {Ensemble, "wire_section",   "電線合奏",        50,"nasal",    "octaves", "spike",      .06, .32, .43, .17, 3510,  .2, .28},

    {Folk,     "wire_thumb",     "電子親指ピアノ", 108,"sine",     "chime",   "sine",       30.9, .07, .13, .18, 3580,  1.8, .62},
    {Folk,     "drone_bag",      "電子バグパイプ", 109,"nasal",    "pulse",   "saw",        -12, .54, .23, .07, 2880,   .3, .13},
    {Folk,     "double_pipe",    "二本の葦笛",      111,"reed",     "fifth",   "reed",       -.29, .73, .05, .18, 2240,   .8, .19},
    {Folk,     "paper_lute",     "電子リュート",     24,"arc",      "spike",   "saw",          12, .27, .08, .22, 1780,  2.1, .48},
    {Folk,     "sun_zither",     "電子ツィター",    107,"hollow",   "drawbar", "comb",         19, .22, .38, .12, 3210,  1.6, .86},
    {Folk,     "salt_flute",     "潮風の笛",         77,"triangle", "octaves", "sine",        .09, .43, .19, .01, 1240,   .5, .28},
    {Folk,     "echo_bowl",      "響きの鉢",        114,"bell",     "arc",     "sine",       16.1, .06, .37, .48, 1800,  2.5, 2.6},
    {Folk,     "dune_horn",      "砂丘の角笛",       69,"formant",  "saw",     "triangle",     -5, .20, .09, .32, 1070,   .8, .38},

    {Texture,  "mica",           "雲母",             99,"chime",    "comb",    "sine",       33.5, .21, .34, .18, 5400, -1.7, .16},
    {Texture,  "sunrise",        "日の出",          100,"arc",      "saw",     "triangle",     12, .27, .41, .04,  750,  2.6, .84},
    {Texture,  "spirits",        "残像",            101,"formant",  "pulse",   "sine",       6.92, .51, .27, .52, 1880,   .9, .35},
    {Texture,  "long_echo",      "遅い反射",        102,"drawbar",  "bell",    "reed",      -12.1, .33, .11, .23, 1620,  1.3, .18},
    {Texture,  "star_map",       "星図",            103,"fifth",    "octaves", "sine",         24, .13, .11, .42, 3300,   .7, .57},
    {Texture,  "reed_dust",      "葦の塵",           97,"reed",     "hollow",  "spike",       .19, .28, .55, .15, 2800, -1.4, .33},
    {Texture,  "abyss",          "深海",            101,"pulse",    "triangle","nasal",       -17, .64, .57, .23,  420,  1.9, .71},
    {Texture,  "northern_arc",   "極光の弧",        103,"comb",     "arc",     "hollow",    11.89, .32, .09, .51, 2710,  1.8, .26},

    {Effect,   "pulse_taiko",    "電子大太鼓",      116,"sine",     "spike",   "sine",          7, .11, .18, .41,  480,  3.2, .54},
    {Effect,   "rubber_tom",     "弾む電子タム",    117,"arc",      "sine",    "triangle",      4, .13, .36, .12,  930,  2.3, .41},
    {Effect,   "synth_drum",     "合成ドラム",      118,"sine",     "hollow",  "sine",       15.4, .21, .92, .57, 2100,  1.8, .33},
    {Effect,   "inverse_metal",  "逆巻く金属",      119,"comb",     "chime",   "spike",      21.6, .38, .83, .82, 1600,  2.7, .74},
    {Effect,   "fret_scrape",    "弦のこすれ",      120,"spike",    "nasal",   "pulse",      24.7, .02, .67, .54, 2800,  1.6, .26},
    {Effect,   "ray",            "光線",            103,"pulse",    "bell",    "sine",      18.37, .09, 1.4, .42, 3450,  2.3, .63},
    {Effect,   "water_drop",     "水滴",             96,"sine",     "arc",     "sine",      21.33, .03, .07, .19, 2540,  1.3, .29},
    {Effect,   "relay_click",    "機械のクリック",  115,"hollow",   "comb",    "chime",      19.5, .18, .54, .77, 1700,  1.1, .10},

    {Scene,    "air_stream",     "息の流れ",        121,"arc",      "sine",    "sine",       10.4, .08, .33, .04, 1230,  .4, .32},
    {Scene,    "breakers",       "波打ち際",        122,"hollow",   "reed",    "sine",      -15.2, .15, .38, .42,  610, 2.6, .94},
    {Scene,    "sunbird",        "小鳥の声",        123,"sine",     "hollow",  "arc",        29.4, .04, .11, .03, 5320,  .9, .07},
    {Scene,    "call_signal",    "呼出しベル",      124,"sine",     "bell",    "sine",       5.78, .65, .07, .21, 3450,  .2, .04},
    {Scene,    "rotor",          "回転翼",          125,"spike",    "triangle","pulse",       -23, .45, .43, .11,  285,  .8, .41},
    {Scene,    "ovation",        "拍手の渦",        126,"comb",     "pulse",   "arc",        19.4, .18, .61, .29, 1370, 1.6, .31},
    {Scene,    "impact",         "衝撃",            127,"arc",      "spike",   "hollow",      -12, .36, .43, .54,  590, 3.8, .015},
    {Scene,    "rain_veil",      "雨の幕",           96,"chime",    "sine",    "pulse",      33.1, .09, .61, .23, 4100,  .5, .43},
    {Scene,    "crosswind",      "横風",            101,"saw",      "comb",    "triangle",  -12.3, .47, .16, .12,  885, 1.3, .61}
};
// clang-format on
} // namespace lac::factory
