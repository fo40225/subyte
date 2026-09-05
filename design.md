# subyte v2 — sub-byte single-element codec 設計計畫

> 目標：藝術品級的、編譯期泛型的、零執行期開銷的 C++ header-only sub-byte floating-point codec。
> 一個 byte 的結構，能查表就查表，能 constexpr 就 constexpr。

---

## 1. 設計原則

1. **只做 encode/decode**：Library 的唯一職責是 sub-byte ↔ float 的轉換。算術交給硬體 fp16/bf16，透過隱式轉換自然銜接。

2. **完全編譯期**：所有 LUT 為 `static constexpr`，所有型別屬性為 compile-time constant。Runtime 只做 array index lookup，零 data-dependent branch。

3. **用多少付多少**：`subyte_t` 本身只是 1-byte storage。LUT 在對應的隱式轉換**第一次被使用**時才實例化。宣告型別不觸發任何 LUT 生成。

4. **隱式轉換到 16-bit，explicit 到 32+ bit**：fp16/bf16 轉換是 implicit（LUT，讓算術自然發生）；fp32/fp64/fp128 轉換是 explicit（compute path，使用者明確選擇精度提升）。

5. **浮點行為全部開出來**：Inf、NaN encoding、負零、subnormal、rounding mode — 都是獨立的 compile-time 開關，不再用一個 enum 打包。

---

## 2. 型別參數設計

### 2.1 列舉型別

```cpp
namespace subyte {

// NaN encoding scheme
enum class nan_enc : std::uint8_t {
    none,   // no NaN representation; NaN input maps to 0
    ieee,   // exp=all-1, mant≠0 (multiple NaN bit-patterns)
    ocp,    // exp=all-1, mant=all-1 (single canonical NaN)
    fnuz    // sign=1, exp=0, mant=0 (single canonical NaN)
};

// Rounding modes — all deterministic modes known in hardware/software/IEEE 754
enum class round_mode : std::uint8_t {
    // ── IEEE 754-2019 (5 modes) ──────────────────────
    rne,    // roundTiesToEven — IEEE default, RISC-V RNE, x86 default
    rtz,    // roundTowardZero — truncation, C/C++ (int) cast
    rtp,    // roundTowardPositive — ceiling, RISC-V RUP
    rtn,    // roundTowardNegative — floor, RISC-V RDN
    rmm,    // roundTiesToAway — ties to max magnitude, RISC-V RMM, ARM default for some ops
    // ── Non-IEEE deterministic ───────────────────────
    rto     // Round to Odd (jamming) — intermediate rounding to avoid double-rounding;
            // used in software FP implementations (e.g., Muller et al.)
    // ── Not included (non-deterministic, can't bake into LUT) ──
    // stochastic — TPU, Graphcore IPU; requires runtime randomness
    // faithful   — result is one of two nearest, unspecified which
};

// Overflow behavior (value exceeds target range)
enum class overflow_mode : std::uint8_t {
    error,       // don't provide this conversion — requires failure, compile error
    saturate,    // clamp to max/min finite representable value
    saturate_nan,// overflow → NaN (some DSP processors)
    wrap,        // modular wrap-around (meaningful for integer targets)
    inf          // return ±Inf (IEEE 754 default for float overflow; requires has_inf)
};

// Underflow behavior (result is subnormal)
enum class underflow_mode : std::uint8_t {
    gradual,     // keep subnormals — IEEE 754 default
    ftz          // Flush To Zero: subnormal results → zero
};

// Tininess detection (IEEE 754 leaves this implementation-defined)
enum class tininess_mode : std::uint8_t {
    after_rounding,  // detect underflow after rounding (x86, ARM, most hardware)
    before_rounding  // detect underflow before rounding (some older implementations)
};

// FTZ sign behavior (when flushing subnormals to zero)
enum class ftz_sign : std::uint8_t {
    preserve,   // flush to ±0 preserving sign (ARM behavior)
    positive    // always flush to +0 (some x86 implementations)
};

// Input denormal handling
enum class denorm_input : std::uint8_t {
    ieee,       // treat subnormal inputs normally — IEEE 754 default
    daz         // Denormals Are Zero: subnormal inputs → ±0 before conversion
                // (x86 MXCSR DAZ bit, ARM FZ bit)
};

// NaN sign behavior on encode
enum class nan_sign : std::uint8_t {
    canonical,  // all NaN → single canonical NaN, sign ignored (ARM Default NaN mode)
    preserve    // preserve input NaN sign bit when encoding (IEEE 754 recommendation)
};

} // namespace subyte
```

### 2.2 fp_config（C++20 structural NTTP）

```cpp
namespace subyte {

struct fp_config {
    static constexpr int auto_bias = -1;

    // ── Format definition（5）─────────────────────
    int            bias         = auto_bias;                  // -1 = auto: (1 << (E-1)) - 1
    bool           has_inf      = true;                       // Inf representable?
    nan_enc        nan          = nan_enc::ieee;               // NaN encoding scheme
    bool           has_neg_zero = true;                       // -0 distinct from +0?
    bool           has_subnorm  = true;                       // format supports subnormals?

    // ── Rounding（1）──────────────────────────────
    round_mode     round        = round_mode::rne;            // IEEE 754 default

    // ── Overflow（1）──────────────────────────────
    overflow_mode  overflow     = overflow_mode::saturate;    // value exceeds range

    // ── Underflow & subnormal handling（4）────────
    underflow_mode underflow    = underflow_mode::gradual;    // subnormal results
    tininess_mode  tininess     = tininess_mode::after_rounding; // when to detect underflow
    ftz_sign       ftz_sign_    = ftz_sign::preserve;         // FTZ: ±0 or always +0?
    denorm_input   denorm_in    = denorm_input::ieee;         // subnormal input treatment

    // ── NaN behavior（1）──────────────────────────
    nan_sign       nan_sign_    = nan_sign::canonical;        // preserve or canonicalize NaN sign?
};

} // namespace subyte
```

12 個開關：5 個定義格式，7 個定義轉換行為。全部是 compile-time constant，全部 bake 進 LUT。

`overflow_mode::error` 讓超出範圍的隱式轉換不存在（`requires` 失敗）。其他模式讓轉換存在並定義行為。

### 2.3 subyte_t 簽名

```cpp
namespace subyte {

template <int S, int E, int M, fp_config Config = {}>
struct subyte_t {
    std::uint8_t v_;
};

static_assert(sizeof(subyte_t<1,4,3>) == 1);
static_assert(alignof(subyte_t<1,4,3>) == 1);
static_assert(std::is_trivially_copyable_v<subyte_t<1,4,3>>);

} // namespace subyte
```

### 2.4 Constraints（static_assert）

| Constraint | 原因 |
|---|---|
| `S ∈ {0, 1}` | sign 只能 0 或 1 bit |
| `E ≥ 0 ∧ M ≥ 0` | non-negative |
| `1 ≤ S + E + M ≤ 8` | sub-byte，至少 1 bit，至多 8 bit |
| `has_inf → E > 0` | 需要 exponent field 才能編碼 Inf |
| `nan == ieee → E > 0 ∧ M > 0` | IEEE NaN 需要 exp 和 mant field |
| `nan == ocp → E > 0 ∧ M > 0` | OCP NaN 需要 exp 和 mant field |
| `nan == fnuz → S == 1` | FNUZ NaN 用 sign bit 標記 |
| `has_inf ∧ nan ≠ none → M > 0` | 需要 mant 區分 Inf 和 NaN |

違反任一條件 → `static_assert` 失敗，附帶可讀的錯誤訊息。

### 2.5 使用範例

```cpp
using namespace subyte;

// 只給 S, E, M — IEEE 全預設
using fp8_e5m2 = subyte_t<1, 5, 2>;

// 關掉 Inf
using fp8_e4m3fn = subyte_t<1, 4, 3, {.has_inf = false}>;

// FNUZ 全客製
using fp8_e4m3fnuz = subyte_t<1, 4, 3, {
    .bias         = 8,
    .has_inf      = false,
    .nan          = nan_enc::fnuz,
    .has_neg_zero = false,
    .has_subnorm  = true,
    .round        = round_mode::rne
}>;

// RTZ rounding（不同 rounding = 不同型別 = 不同 LUT）
using fp8_e5m2_rtz = subyte_t<1, 5, 2, {.round = round_mode::rtz}>;

// GPU 風格：FTZ + DAZ + saturate
using fp8_e4m3_gpu = subyte_t<1, 4, 3, {
    .has_inf = false,
    .round = round_mode::rne,
    .overflow = overflow_mode::saturate,
    .underflow = underflow_mode::ftz,
    .denorm_in = denorm_input::daz
}>;

// 嚴格模式：超出範圍就不給你編譯
using fp8_e5m2_strict = subyte_t<1, 5, 2, {.overflow = overflow_mode::error}>;
```

---

## 3. LUT 架構

### 3.1 核心原則：Storage 與 LUT 解耦

LUT 不住在 `subyte_t` 裡，住在獨立的 helper template 裡：

```cpp
namespace detail {

template <typename From, typename To>
struct convert_lut {
    static constexpr auto table = build_table(); // 只在被 ODR-use 時實例化
};

} // namespace detail
```

效果：`subyte_t<1,4,3> x;` 不觸發任何 LUT。`subyte_t<1,4,3> x(some_fp16);` 才觸發 `convert_lut<float16_t, subyte_t<1,4,3>>` 的實例化。

### 3.2 LUT：就兩張表

每個 `subyte_t<S,E,M,Config>` 實例**最多只有兩張表**：

| LUT | 大小 | 用途 |
|-----|------|------|
| `sb_to_fp16[256]` | **512 B** | decode（subyte → fp16） |
| `fp16_to_sb[65536]` | **64 KB** | encode（fp16 → subyte） |

超出 fp16 range（max > 65504）的格式改用 bf16 版本（同大小）。Compile-time 自動選擇，永遠只有一組。

subyte↔subyte 轉換額外觸發：`sb_a_to_sb_b[256]`（256 B per pair）。

其他所有型別（int8/16/32/64、float32/64/128）的轉換**由編譯器的 standard conversion 處理**，不需要額外 LUT。

### 3.3 bf16 涵蓋所有 sub-byte 組合

| | fp16 | bf16 |
|---|---|---|
| max range | ≈ 65504 | ≈ 3.4 × 10^38 |
| mantissa | 10 bit | 7 bit |
| 涵蓋 E ≤ 5 | ✓ | ✓ |
| 涵蓋 E8M0（max = 2^127） | ✗ | ✓（2^127 < 3.4×10^38）|
| sub-byte M ≤ 7 decode 精確 | ✓（10 ≥ 7） | ✓（7 ≥ 7）|

**沒有任何 S × E × M 組合超出 bf16 range。fp16 優先（精度更好），bf16 保底（range 更大）。**

### 3.4 LUT 計算路徑

LUT 生成邏輯：

1. **Decode LUT**（subyte → fp16/bf16）：遍歷 0..2^B-1，每個 bit pattern 做 bit-level decode 為 float32，再轉到目標 16-bit 型別。
2. **Encode LUT**（fp16/bf16 → subyte）：遍歷 0..65535，每個 bit pattern 解碼為 float32，再走 encode 邏輯。

中間計算使用 **float32**。行為設定（round/overflow/ftz/daz）bake 進 LUT。

---

## 4. 轉換

### 4.1 核心設計：一個 constructor、一個 operator、編譯器處理其餘

```cpp
template <int S, int E, int M, fp_config Config>
struct subyte_t {
    constexpr subyte_t() noexcept;

    struct raw_t {};
    explicit constexpr subyte_t(raw_t, std::uint8_t bits) noexcept;

    // ── THE encode ──────────────────────────────────────
    constexpr subyte_t(std::float16_t) noexcept;         // implicit, LUT (64KB)

    // ── THE decode ──────────────────────────────────────
    constexpr operator std::float16_t() const noexcept;  // implicit, LUT (512B)

    // ── subyte ↔ subyte（C++ 不允許鏈接兩個 user-defined conversion）
    template <int S2, int E2, int M2, fp_config C2>
    constexpr subyte_t(subyte_t<S2, E2, M2, C2>) noexcept;  // implicit, LUT (256B)

    [[nodiscard]] constexpr std::uint8_t raw_bits() const noexcept;
};
```

三個轉換。兩張表。完畢。

超出 fp16 range 的格式改用 `std::bfloat16_t` 版本（compile-time 自動選擇）。

### 4.2 編譯器自動補完 `<cstdint>` + `<stdfloat>` 全部型別

C++ 隱式轉換鏈：**一次 user-defined + 前後任意 standard conversions**。
`<stdfloat>` 型別之間、整數 ↔ 浮點之間都是 standard conversion。

```cpp
subyte::fp8_e5m2 x;

// ── Decode: subyte →(user-defined)→ fp16 →(standard)→ target ──
int n = x;                  // subyte → fp16 → int        ✓
double d = x;               // subyte → fp16 → double     ✓
int64_t big = x;            // subyte → fp16 → int64_t    ✓
std::float32_t f = x;       // subyte → fp16 → float32    ✓
std::float128_t q = x;      // subyte → fp16 → float128   ✓

// ── Encode: source →(standard)→ fp16 →(user-defined)→ subyte ──
subyte::fp8_e5m2 a = 42;    // int → fp16 → subyte        ✓
subyte::fp8_e5m2 b = 3.14;  // double → fp16 → subyte     ✓
subyte::fp8_e5m2 c = int16_t(1000);  // int16 → fp16 → subyte  ✓
```

13 個型別 × 雙向 = **26 個轉換路徑，零額外程式碼，零額外 LUT。**

### 4.3 算術自然透過 fp16 發生

只有一個 user-defined conversion → 編譯器沒有歧義：

```cpp
subyte::fp8_e5m2 a, b;

auto c = a + b;                 // → fp16 + fp16 → fp16 ✓ 唯一路徑，無 ambiguity
subyte::fp8_e5m2 d = a + b;    // → fp16 + fp16 → fp16 → subyte ✓
float f = a * b;                // → fp16 * fp16 → fp16 → float ✓
int n = a - b;                  // → fp16 - fp16 → fp16 → int ✓
```

### 4.4 行為設定如何生效

fp_config 的 12 個開關全部 **bake 進 LUT**：

| 開關 | 影響哪張 LUT | 效果 |
|------|-------------|------|
| `round` | encode | fp16 值落在兩個 sub-byte 值中間時的選擇 |
| `overflow` | encode | fp16 Inf / 超大值 → saturate / saturate_nan / wrap / Inf |
| `underflow` | encode | 結果是 subnormal → 保留 or flush |
| `tininess` | encode | 在 rounding 前或後判斷 underflow |
| `ftz_sign_` | encode | flush to ±0（preserve）or +0（positive） |
| `denorm_in` | decode | subnormal input → 正常值 or ±0 |
| `nan_sign_` | encode | NaN 的 sign bit → preserve or canonical |

不同 Config = 不同型別 = 不同 LUT 內容 = zero runtime branching。

### 4.5 Double rounding 安全性

所有非 fp16 型別先經過 standard conversion 到 fp16，再查 encode LUT。

> fp16 rounding 誤差 ≤ 2^(e−11)。Sub-byte 半 ULP = 2^(e−M−1)。
> 失敗條件：M ≥ 10。因為 M ≤ 7，**永遠安全。**

---

## 5. Metadata

### 5.1 std::numeric_limits 特化

```cpp
template <int S, int E, int M, subyte::fp_config C>
struct std::numeric_limits<subyte::subyte_t<S, E, M, C>> {
    static constexpr bool is_specialized = true;
    static constexpr bool is_signed      = (S == 1);
    static constexpr bool is_integer     = false;
    static constexpr bool is_exact       = false;
    static constexpr bool is_bounded     = true;
    static constexpr bool is_modular     = false;
    static constexpr bool has_infinity   = /* from Config */;
    static constexpr bool has_quiet_NaN  = /* from Config */;
    static constexpr bool has_signaling_NaN = false;
    static constexpr auto has_denorm     = /* from Config */;

    static constexpr int digits       = M + (E > 0 ? 1 : 0); // mantissa bits + implicit
    static constexpr int digits10     = /* floor(digits * log10(2)) */;
    static constexpr int max_digits10 = /* ceil((digits + 1) * log10(2)) */;
    static constexpr int radix        = 2;
    static constexpr int min_exponent = /* 2 - bias */;
    static constexpr int max_exponent = /* depends on kind */;

    static constexpr T min() noexcept;        // smallest positive normal
    static constexpr T max() noexcept;        // largest finite
    static constexpr T lowest() noexcept;     // most negative finite (signed: -max, unsigned: 0)
    static constexpr T epsilon() noexcept;    // ULP at 1.0
    static constexpr T round_error() noexcept;
    static constexpr T infinity() noexcept;   // Inf if supported, else 0
    static constexpr T quiet_NaN() noexcept;  // NaN if supported, else 0
    static constexpr T denorm_min() noexcept; // smallest positive subnormal
};
```

### 5.2 Custom traits（`subyte::traits<T>`）

`std::numeric_limits` 不夠的，在 `subyte::traits<T>` 裡補齊：

```cpp
namespace subyte {

template <typename T>
struct traits; // primary undefined; specialized for subyte_t

template <int S, int E, int M, fp_config C>
struct traits<subyte_t<S, E, M, C>> {
    // Layout
    static constexpr int sign_bits     = S;
    static constexpr int exponent_bits = E;
    static constexpr int mantissa_bits = M;
    static constexpr int bit_width     = S + E + M;
    static constexpr int bias          = /* effective bias */;
    static constexpr fp_config config  = C;

    // Value set statistics
    static constexpr int total_patterns  = 1 << bit_width;      // 2^B
    static constexpr int nan_count       = /* from encoding */;  // NaN bit-pattern 數量
    static constexpr int inf_count       = /* 0, 1, or 2 */;
    static constexpr int finite_count    = total_patterns - nan_count - inf_count;
    static constexpr int zero_count      = /* 1 or 2 */;        // +0 and maybe -0

    // Enumerate ALL representable finite values (sorted, ascending)
    static constexpr auto all_values() noexcept
        -> std::array<subyte_t<S,E,M,C>, finite_count>;

    // Navigation
    static constexpr T next(T x) noexcept;  // next representable value > x
    static constexpr T prev(T x) noexcept;  // next representable value < x
    static constexpr T ulp(T x) noexcept;   // unit in the last place at x

    // Classification (returns subyte-specific enum, richer than fpclassify)
    enum class value_class { pos_zero, neg_zero, pos_subnorm, neg_subnorm,
                             pos_normal, neg_normal, pos_inf, neg_inf, nan };
    static constexpr value_class classify(T x) noexcept;

    // Bit-pattern validity
    static constexpr bool is_canonical(std::uint8_t bits) noexcept;
};

} // namespace subyte
```

### 5.3 Exhaustive testing（sub-byte 的獨特優勢）

因為最多 256 個值，所有性質都可以 **窮舉驗證**：

```cpp
constexpr bool round_trip_ok = [] {
    using T = subyte::fp8_e5m2;
    for (int i = 0; i < (1 << subyte::traits<T>::bit_width); ++i) {
        T x(T::raw_t{}, static_cast<std::uint8_t>(i));
        std::float16_t f = x;                   // implicit decode LUT
        T y = f;                                 // implicit encode LUT
        if (!subyte::isnan(x) && x.raw_bits() != y.raw_bits()) return false;
    }
    return true;
}();
static_assert(round_trip_ok);
```

測試策略：**所有 predefined type 的 fp16 round-trip 都 `static_assert` 窮舉正確性。**

---

## 6. 預定義型別

```cpp
namespace subyte {

// ══════════════════════════════════════════════════════════
// OCP OFP8 (arXiv:2209.05433, OCP FP8 Spec Rev 1.0 2023-12-01)
// ══════════════════════════════════════════════════════════

// E5M2: IEEE 754 conventions (Inf + NaN), bias=15, max=57344
using fp8_e5m2       = subyte_t<1, 5, 2>;

// E4M3: no Inf, NaN=S.1111.111 only (ocp: exp=all1 mant=all1), bias=7, max=448
using fp8_e4m3       = subyte_t<1, 4, 3, {
    .has_inf = false, .nan = nan_enc::ocp
}>;

// ══════════════════════════════════════════════════════════
// AMD CDNA3 FNUZ (ROCm, arXiv:2206.02915)
// "Finite, No Unknown or Zero-sign"
// NaN = sign=1 exp=0 mant=0, bias += 1, no neg zero
// ══════════════════════════════════════════════════════════

using fp8_e4m3fnuz   = subyte_t<1, 4, 3, {
    .bias = 8, .has_inf = false,
    .nan = nan_enc::fnuz, .has_neg_zero = false
}>;
using fp8_e5m2fnuz   = subyte_t<1, 5, 2, {
    .bias = 16, .has_inf = false,
    .nan = nan_enc::fnuz, .has_neg_zero = false
}>;

// ══════════════════════════════════════════════════════════
// OCP Microscaling (MX) v1.0 element types
// FP8: same as OFP8 (adopted by reference)
// FP6/FP4: NO Inf, NO NaN — all bit patterns are finite
// ══════════════════════════════════════════════════════════

// MX FP8: identical to OFP8
using mx_e5m2        = fp8_e5m2;
using mx_e4m3        = fp8_e4m3;

// MX FP6 E3M2: bias=3, no Inf, no NaN, max=28.0
using mx_e3m2        = subyte_t<1, 3, 2, {
    .has_inf = false, .nan = nan_enc::none
}>;

// MX FP6 E2M3: bias=1, no Inf, no NaN, max=7.5
using mx_e2m3        = subyte_t<1, 2, 3, {
    .has_inf = false, .nan = nan_enc::none
}>;

// MX FP4 E2M1: bias=1, no Inf, no NaN, max=6.0
using mx_e2m1        = subyte_t<1, 2, 1, {
    .has_inf = false, .nan = nan_enc::none
}>;

// MX INT8: two's complement with implicit scale 2^-6
// S=1, 1 integer bit, 6 fractional bits, range ±1.984375
// NOTE: implicit scale factor not captured by S/E/M — raw values are [-128,127]
using mx_int8        = subyte_t<1, 0, 7, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;

// ══════════════════════════════════════════════════════════
// OCP E8M0 (MX scale factor)
// Unsigned, exponent-only, bias=127, range 2^-127 to 2^127
// NaN = 11111111 (all ones), NO zero representation
// ══════════════════════════════════════════════════════════

using e8m0           = subyte_t<0, 8, 0, {
    .bias = 127, .has_inf = false, .nan = nan_enc::ocp,
    .has_neg_zero = false, .has_subnorm = false
}>;

// ══════════════════════════════════════════════════════════
// Plain integer modes (not MX — no implicit scale)
// ══════════════════════════════════════════════════════════

using uint8          = subyte_t<0, 0, 8, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;
using int8           = subyte_t<1, 0, 7, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;
using uint4          = subyte_t<0, 0, 4, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;
using int4           = subyte_t<1, 0, 3, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;
using uint2          = subyte_t<0, 0, 2, {
    .has_inf = false, .nan = nan_enc::none,
    .has_neg_zero = false, .has_subnorm = false
}>;

} // namespace subyte
```

---

## 7. 不做的事

### 不做的功能

| 不做 | 原因 |
|------|------|
| Arithmetic operators / 數學函式 | 算術透過隱式轉換 + 硬體 fp16 自然發生，無需 library 介入 |
| Per-operation LUT（加法表、乘法表…） | 隱式轉換已提供相同路徑，零額外 LUT |
| Buffer packing（多個 sub-byte 值塞進一個 byte） | 超出 single-element codec 的範圍 |
| Block scaling / microscaling（shared scale factor） | tensor 層級的抽象 |
| SIMD vectorization | 留給呼叫端；LUT 可直接搬進 SIMD register |
| Framework integration（NumPy, PyTorch, TF） | 留給 binding layer |
| NF4（non-uniform quantization） | 不遵循 S/E/M layout，需要完全不同的抽象 |
| NaN payload preservation | sub-byte mantissa 太窄（1-7 bit），payload 無實用價值 |
| Signaling NaN（SNaN） | sub-byte 格式沒有 SNaN/QNaN 區分的空間 |

### 不做的浮點行為模式（不能 bake 進 constexpr LUT）

| 模式 | 來源 | 為什麼不能 LUT |
|------|------|---------------|
| **Stochastic rounding** | Google TPU、Graphcore IPU、ML training | 需要 runtime randomness — 同一輸入不同結果，無法預計算 |
| **Faithful rounding** | 數學函式庫（libm） | 結果是兩個最近值之一但不指定哪個 — 不確定性 |
| **IEEE 754 exception flags**（overflow/underflow/inexact） | IEEE 754-2019 §7 | LUT lookup 沒有 side effect — 無法在查表的同時設 flag；可用 `constexpr` 查詢函式替代 |

---

## 8. 與 v1 的主要差異摘要

| 面向 | v1 | v2 |
|------|----|----|
| 浮點行為設定 | `type_enum`（4 種打包） | `fp_config`（12 個獨立開關） |
| 轉換 | 只有 `float16_t`（**explicit**） | fp16（**implicit**），其餘由 standard conversion 鏈接 |
| 可轉換的型別 | 1 個 | 13 個（`<cstdint>` + `<stdfloat>`），零額外程式碼 |
| Rounding | 硬編碼 RNE | 6 modes（IEEE 754 全部 + RTO） |
| Overflow | 硬編碼 saturate | 5 modes（error/saturate/saturate_nan/wrap/inf） |
| Underflow | 硬編碼 gradual | gradual/ftz × before/after rounding × preserve/positive sign |
| Denormal input | 硬編碼 IEEE | ieee/daz |
| NaN sign | 未定義 | canonical/preserve |
| 算術 | 無 | 自動透過 fp16 發生（唯一 user-defined conversion → 無歧義） |
| LUT 數量 | 2 張（綁在型別上） | 2 張（解耦，使用時才觸發） |
| Metadata | 藏在 `detail::` | `std::numeric_limits` + `subyte::traits` |
| 測試 | 只測版本號 | 所有 predefined type 的 round-trip 窮舉 `static_assert` |

---

## 9. 參考文件索引

| 檔案 | 說明 |
|------|------|
| [reference/754-2019.pdf](reference/754-2019.pdf) | IEEE 754-2019 — IEEE Standard for Floating-Point Arithmetic |
| [reference/2209.05433v2.pdf](reference/2209.05433v2.pdf) | FP8 Formats for Deep Learning (NVIDIA/ARM/Intel, arXiv:2209.05433) — OFP8 E4M3/E5M2 的原始論文 |
| [reference/2206.02915v1.pdf](reference/2206.02915v1.pdf) | 8-bit Numerical Formats for Deep Neural Networks (Graphcore, arXiv:2206.02915) — FNUZ 變體的來源 |
| [reference/OCP 8-bit Floating Point Specification (OFP8) Revision 1.0 2023-12-01.pdf](reference/OCP%208-bit%20Floating%20Point%20Specification%20(OFP8)%20Revision%201.0%202023-12-01.pdf) | OCP OFP8 Spec Rev 1.0 — E4M3 (bias=7, no Inf, NaN=ocp) 和 E5M2 (bias=15, IEEE) 的正式規格 |
| [reference/OCP_Microscaling Formats (MX) v1.0 Spec_Final.pdf](reference/OCP_Microscaling%20Formats%20(MX)%20v1.0%20Spec_Final.pdf) | OCP MX Spec v1.0 — FP8/FP6/FP4/INT8/E8M0 element types 和 block scaling 的正式規格 |
| [reference/Data types and precision support — AMD ROCm 7.14.0.pdf](reference/Data%20types%20and%20precision%20support%20%E2%80%94%20AMD%20ROCm%207.14.0.pdf) | AMD ROCm 7.14.0 data types — CDNA3 FNUZ (E4M3/E5M2) 和 FP4/FP6 的硬體支援矩陣 |
