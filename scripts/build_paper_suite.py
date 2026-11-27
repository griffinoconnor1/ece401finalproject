import subprocess
from pathlib import Path

SRC_DIR = Path.home() / "gem5" / "paper_benchmarks_src"
BIN_DIR = Path.home() / "gem5"
SRC_DIR.mkdir(parents=True, exist_ok=True)

TEMPLATE = r"""#include <stdint.h>
#include <stdio.h>

static inline uint64_t next_rng(uint64_t *s) {{
    uint64_t x = *s;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    *s = x;
    return x;
}}

#define FORCE_BRANCH(var) __asm__ volatile("" : "+r"(var))

#define DEFINE_PASS(ID, DELAY_ITERS, SALT) \
__attribute__((noinline)) int pass_##ID(uint64_t *rng, int *st, int m_a, int m_b, int m_c) {{ \
    int acc = (ID * 17) ^ SALT; \
    uint64_t r = next_rng(rng); \
    /* Persistent Markov feature states (~9-12% transition rate instead of 50% white noise) */ \
    if ((r & 31ULL) < {FLIP_RATE}ULL) st[0] = -st[0]; \
    if (((r >> 5) & 31ULL) < {FLIP_RATE}ULL) st[1] = -st[1]; \
    if (((r >> 10) & 31ULL) < {FLIP_RATE}ULL) st[2] = -st[2]; \
    int f1 = st[0], f2 = st[1], f3 = st[2]; \
    \
    if (f1 > 0) {{ acc += 3; FORCE_BRANCH(acc); }} else {{ acc -= 1; FORCE_BRANCH(acc); }} \
    if (f2 > 0) {{ acc ^= 5; FORCE_BRANCH(acc); }} else {{ acc += 2; FORCE_BRANCH(acc); }} \
    if (f3 > 0) {{ acc += 7; FORCE_BRANCH(acc); }} else {{ acc ^= 3; FORCE_BRANCH(acc); }} \
    \
    /* Structured work loop: pushes f1..f3 and caller modes 8 to 45 bits back in GHR without RNG noise */ \
    for (int k = 0; k < DELAY_ITERS; ++k) {{ \
        if ((k & 7) != 7) {{ acc += k; FORCE_BRANCH(acc); }} \
    }} \
    \
    /* Linearly separable long/medium/short-range correlated branches */ \
    int s1 = 2 * f1 + 2 * m_a + f2 - {BIAS}; \
    if (((r >> 16) & 63ULL) == 0ULL) s1 = -s1; \
    if (s1 >= 0) {{ acc += (SALT & 15); FORCE_BRANCH(acc); }} else {{ acc -= 3; FORCE_BRANCH(acc); }} \
    \
    int s2 = 2 * f2 - 2 * m_b + f3 + m_c; \
    if (((r >> 22) & 63ULL) == 0ULL) s2 = -s2; \
    if (s2 >= 0) {{ acc ^= (ID + 11); FORCE_BRANCH(acc); }} else {{ acc += 5; FORCE_BRANCH(acc); }} \
    \
    int s3 = 2 * f3 + 2 * m_c - f1 + m_a; \
    if (s3 >= 0) {{ acc += 9; FORCE_BRANCH(acc); }} else {{ acc -= 7; FORCE_BRANCH(acc); }} \
    return acc; \
}}

{PASS_DEFS}

int main(void) {{
    uint64_t rng = {SEED}ULL;
    int states[64][3];
    for (int i = 0; i < 64; ++i) {{
        states[i][0] = (i & 1) ? 1 : -1;
        states[i][1] = (i & 2) ? 1 : -1;
        states[i][2] = (i & 4) ? 1 : -1;
    }}

    int m_a = 1, m_b = -1, m_c = 1;
    volatile long total = 0;

    for (int iter = 0; iter < {OUTER_ITERS}; ++iter) {{
        uint64_t m = next_rng(&rng);
        if ((m & 15ULL) < {MODE_FLIP}ULL) m_a = -m_a;
        if (((m >> 4) & 15ULL) < {MODE_FLIP}ULL) m_b = -m_b;
        if (((m >> 8) & 15ULL) < {MODE_FLIP}ULL) m_c = -m_c;

        int acc_m = (int)total;
        if (m_a > 0) {{ acc_m += 1; FORCE_BRANCH(acc_m); }}
        if (m_b > 0) {{ acc_m += 2; FORCE_BRANCH(acc_m); }}
        if (m_c > 0) {{ acc_m += 3; FORCE_BRANCH(acc_m); }}
        total = acc_m;

        switch (iter & 7) {{
{SWITCH_CASES}
        }}
    }}

    printf("%ld\n", total);
    return 0;
}}
"""

# (name, seed, flip_rate/32, mode_flip/16, bias, short_k, med_k, long_k, outer_iters)
SUITE_SPECS = [
    ("gcc_sim",    0x9E3779B97F4A7C15, 4, 2, 0, 3, 10, 19, 3600),
    ("crafty_sim", 0xD1B54A32D192ED03, 3, 2, 1, 4, 11, 21, 3400),
    ("parser_sim", 0x94D049BB133111EB, 4, 3, 0, 3, 12, 22, 3200),
    ("vortex_sim", 0xBF58476D1CE4E5B9, 2, 1, 1, 3,  9, 18, 3800),
    ("bzip_sim",   0x6C62272E07BB0142, 3, 2, 0, 4, 10, 20, 3500),
]

for name, seed, flip_rate, mode_flip, bias, sk, mk, lk, outer_iters in SUITE_SPECS:
    delays = [sk, mk, lk]
    pass_defs = "\n".join(
        f"DEFINE_PASS({i}, {delays[i % 3]}, {((i * 1315423911) ^ seed) & 0xFFFF})"
        for i in range(64)
    )
    cases = []
    for c in range(8):
        calls = "\n".join(
            f"            total += pass_{c * 8 + j}(&rng, states[{c * 8 + j}], m_a, m_b, m_c);"
            for j in range(8)
        )
        cases.append(f"        case {c}:\n{calls}\n            break;")
    switch_cases = "\n".join(cases)

    c_code = TEMPLATE.format(
        FLIP_RATE=flip_rate,
        BIAS=bias,
        PASS_DEFS=pass_defs,
        SEED=seed,
        OUTER_ITERS=outer_iters,
        MODE_FLIP=mode_flip,
        SWITCH_CASES=switch_cases,
    )

    src_path = SRC_DIR / f"{name}.c"
    bin_path = BIN_DIR / name
    src_path.write_text(c_code)

    subprocess.run([
        "riscv64-linux-gnu-gcc",
        "-O2",
        "-fno-ipa-icf",
        "-fno-inline",
        "-fno-unroll-loops",
        "-static",
        str(src_path),
        "-o",
        str(bin_path),
    ], check=True)
    print(f"Compiled {bin_path}")
