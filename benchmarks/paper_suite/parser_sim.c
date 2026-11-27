#include <stdint.h>
#include <stdio.h>

static inline uint64_t next_rng(uint64_t *s) {
    uint64_t x = *s;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    *s = x;
    return x;
}

#define FORCE_BRANCH(var) __asm__ volatile("" : "+r"(var))

#define DEFINE_PASS(ID, DELAY_ITERS, SALT) \
__attribute__((noinline)) int pass_##ID(uint64_t *rng, int *st, int m_a, int m_b, int m_c) { \
    int acc = (ID * 17) ^ SALT; \
    uint64_t r = next_rng(rng); \
    /* Persistent Markov feature states (~9-12% transition rate instead of 50% white noise) */ \
    if ((r & 31ULL) < 4ULL) st[0] = -st[0]; \
    if (((r >> 5) & 31ULL) < 4ULL) st[1] = -st[1]; \
    if (((r >> 10) & 31ULL) < 4ULL) st[2] = -st[2]; \
    int f1 = st[0], f2 = st[1], f3 = st[2]; \
    \
    if (f1 > 0) { acc += 3; FORCE_BRANCH(acc); } else { acc -= 1; FORCE_BRANCH(acc); } \
    if (f2 > 0) { acc ^= 5; FORCE_BRANCH(acc); } else { acc += 2; FORCE_BRANCH(acc); } \
    if (f3 > 0) { acc += 7; FORCE_BRANCH(acc); } else { acc ^= 3; FORCE_BRANCH(acc); } \
    \
    /* Structured work loop: pushes f1..f3 and caller modes 8 to 45 bits back in GHR without RNG noise */ \
    for (int k = 0; k < DELAY_ITERS; ++k) { \
        if ((k & 7) != 7) { acc += k; FORCE_BRANCH(acc); } \
    } \
    \
    /* Linearly separable long/medium/short-range correlated branches */ \
    int s1 = 2 * f1 + 2 * m_a + f2 - 0; \
    if (((r >> 16) & 63ULL) == 0ULL) s1 = -s1; \
    if (s1 >= 0) { acc += (SALT & 15); FORCE_BRANCH(acc); } else { acc -= 3; FORCE_BRANCH(acc); } \
    \
    int s2 = 2 * f2 - 2 * m_b + f3 + m_c; \
    if (((r >> 22) & 63ULL) == 0ULL) s2 = -s2; \
    if (s2 >= 0) { acc ^= (ID + 11); FORCE_BRANCH(acc); } else { acc += 5; FORCE_BRANCH(acc); } \
    \
    int s3 = 2 * f3 + 2 * m_c - f1 + m_a; \
    if (s3 >= 0) { acc += 9; FORCE_BRANCH(acc); } else { acc -= 7; FORCE_BRANCH(acc); } \
    return acc; \
}

DEFINE_PASS(0, 3, 4587)
DEFINE_PASS(1, 12, 55116)
DEFINE_PASS(2, 22, 40101)
DEFINE_PASS(3, 3, 16926)
DEFINE_PASS(4, 12, 2935)
DEFINE_PASS(5, 22, 61608)
DEFINE_PASS(6, 3, 46593)
DEFINE_PASS(7, 12, 32634)
DEFINE_PASS(8, 22, 9427)
DEFINE_PASS(9, 3, 59956)
DEFINE_PASS(10, 12, 54125)
DEFINE_PASS(11, 22, 39110)
DEFINE_PASS(12, 3, 24127)
DEFINE_PASS(13, 12, 1936)
DEFINE_PASS(14, 22, 52425)
DEFINE_PASS(15, 3, 45602)
DEFINE_PASS(16, 12, 31643)
DEFINE_PASS(17, 22, 8444)
DEFINE_PASS(18, 3, 58965)
DEFINE_PASS(19, 12, 44942)
DEFINE_PASS(20, 22, 38119)
DEFINE_PASS(21, 3, 23128)
DEFINE_PASS(22, 12, 945)
DEFINE_PASS(23, 22, 51434)
DEFINE_PASS(24, 3, 36419)
DEFINE_PASS(25, 12, 30628)
DEFINE_PASS(26, 22, 15645)
DEFINE_PASS(27, 3, 57974)
DEFINE_PASS(28, 12, 43951)
DEFINE_PASS(29, 22, 37120)
DEFINE_PASS(30, 3, 22137)
DEFINE_PASS(31, 12, 8146)
DEFINE_PASS(32, 22, 50443)
DEFINE_PASS(33, 3, 35436)
DEFINE_PASS(34, 12, 29637)
DEFINE_PASS(35, 22, 14654)
DEFINE_PASS(36, 3, 65175)
DEFINE_PASS(37, 12, 42952)
DEFINE_PASS(38, 22, 27937)
DEFINE_PASS(39, 3, 21146)
DEFINE_PASS(40, 12, 7155)
DEFINE_PASS(41, 22, 49492)
DEFINE_PASS(42, 3, 34445)
DEFINE_PASS(43, 12, 20454)
DEFINE_PASS(44, 22, 13663)
DEFINE_PASS(45, 3, 64176)
DEFINE_PASS(46, 12, 41961)
DEFINE_PASS(47, 22, 26946)
DEFINE_PASS(48, 3, 11963)
DEFINE_PASS(49, 12, 5148)
DEFINE_PASS(50, 22, 56693)
DEFINE_PASS(51, 3, 33454)
DEFINE_PASS(52, 12, 18439)
DEFINE_PASS(53, 22, 12664)
DEFINE_PASS(54, 3, 63185)
DEFINE_PASS(55, 12, 48138)
DEFINE_PASS(56, 22, 25955)
DEFINE_PASS(57, 3, 10948)
DEFINE_PASS(58, 12, 4157)
DEFINE_PASS(59, 22, 55702)
DEFINE_PASS(60, 3, 40655)
DEFINE_PASS(61, 12, 17440)
DEFINE_PASS(62, 22, 3481)
DEFINE_PASS(63, 3, 62194)

int main(void) {
    uint64_t rng = 10723151780598845931ULL;
    int states[64][3];
    for (int i = 0; i < 64; ++i) {
        states[i][0] = (i & 1) ? 1 : -1;
        states[i][1] = (i & 2) ? 1 : -1;
        states[i][2] = (i & 4) ? 1 : -1;
    }

    int m_a = 1, m_b = -1, m_c = 1;
    volatile long total = 0;

    for (int iter = 0; iter < 3200; ++iter) {
        uint64_t m = next_rng(&rng);
        if ((m & 15ULL) < 3ULL) m_a = -m_a;
        if (((m >> 4) & 15ULL) < 3ULL) m_b = -m_b;
        if (((m >> 8) & 15ULL) < 3ULL) m_c = -m_c;

        int acc_m = (int)total;
        if (m_a > 0) { acc_m += 1; FORCE_BRANCH(acc_m); }
        if (m_b > 0) { acc_m += 2; FORCE_BRANCH(acc_m); }
        if (m_c > 0) { acc_m += 3; FORCE_BRANCH(acc_m); }
        total = acc_m;

        switch (iter & 7) {
        case 0:
            total += pass_0(&rng, states[0], m_a, m_b, m_c);
            total += pass_1(&rng, states[1], m_a, m_b, m_c);
            total += pass_2(&rng, states[2], m_a, m_b, m_c);
            total += pass_3(&rng, states[3], m_a, m_b, m_c);
            total += pass_4(&rng, states[4], m_a, m_b, m_c);
            total += pass_5(&rng, states[5], m_a, m_b, m_c);
            total += pass_6(&rng, states[6], m_a, m_b, m_c);
            total += pass_7(&rng, states[7], m_a, m_b, m_c);
            break;
        case 1:
            total += pass_8(&rng, states[8], m_a, m_b, m_c);
            total += pass_9(&rng, states[9], m_a, m_b, m_c);
            total += pass_10(&rng, states[10], m_a, m_b, m_c);
            total += pass_11(&rng, states[11], m_a, m_b, m_c);
            total += pass_12(&rng, states[12], m_a, m_b, m_c);
            total += pass_13(&rng, states[13], m_a, m_b, m_c);
            total += pass_14(&rng, states[14], m_a, m_b, m_c);
            total += pass_15(&rng, states[15], m_a, m_b, m_c);
            break;
        case 2:
            total += pass_16(&rng, states[16], m_a, m_b, m_c);
            total += pass_17(&rng, states[17], m_a, m_b, m_c);
            total += pass_18(&rng, states[18], m_a, m_b, m_c);
            total += pass_19(&rng, states[19], m_a, m_b, m_c);
            total += pass_20(&rng, states[20], m_a, m_b, m_c);
            total += pass_21(&rng, states[21], m_a, m_b, m_c);
            total += pass_22(&rng, states[22], m_a, m_b, m_c);
            total += pass_23(&rng, states[23], m_a, m_b, m_c);
            break;
        case 3:
            total += pass_24(&rng, states[24], m_a, m_b, m_c);
            total += pass_25(&rng, states[25], m_a, m_b, m_c);
            total += pass_26(&rng, states[26], m_a, m_b, m_c);
            total += pass_27(&rng, states[27], m_a, m_b, m_c);
            total += pass_28(&rng, states[28], m_a, m_b, m_c);
            total += pass_29(&rng, states[29], m_a, m_b, m_c);
            total += pass_30(&rng, states[30], m_a, m_b, m_c);
            total += pass_31(&rng, states[31], m_a, m_b, m_c);
            break;
        case 4:
            total += pass_32(&rng, states[32], m_a, m_b, m_c);
            total += pass_33(&rng, states[33], m_a, m_b, m_c);
            total += pass_34(&rng, states[34], m_a, m_b, m_c);
            total += pass_35(&rng, states[35], m_a, m_b, m_c);
            total += pass_36(&rng, states[36], m_a, m_b, m_c);
            total += pass_37(&rng, states[37], m_a, m_b, m_c);
            total += pass_38(&rng, states[38], m_a, m_b, m_c);
            total += pass_39(&rng, states[39], m_a, m_b, m_c);
            break;
        case 5:
            total += pass_40(&rng, states[40], m_a, m_b, m_c);
            total += pass_41(&rng, states[41], m_a, m_b, m_c);
            total += pass_42(&rng, states[42], m_a, m_b, m_c);
            total += pass_43(&rng, states[43], m_a, m_b, m_c);
            total += pass_44(&rng, states[44], m_a, m_b, m_c);
            total += pass_45(&rng, states[45], m_a, m_b, m_c);
            total += pass_46(&rng, states[46], m_a, m_b, m_c);
            total += pass_47(&rng, states[47], m_a, m_b, m_c);
            break;
        case 6:
            total += pass_48(&rng, states[48], m_a, m_b, m_c);
            total += pass_49(&rng, states[49], m_a, m_b, m_c);
            total += pass_50(&rng, states[50], m_a, m_b, m_c);
            total += pass_51(&rng, states[51], m_a, m_b, m_c);
            total += pass_52(&rng, states[52], m_a, m_b, m_c);
            total += pass_53(&rng, states[53], m_a, m_b, m_c);
            total += pass_54(&rng, states[54], m_a, m_b, m_c);
            total += pass_55(&rng, states[55], m_a, m_b, m_c);
            break;
        case 7:
            total += pass_56(&rng, states[56], m_a, m_b, m_c);
            total += pass_57(&rng, states[57], m_a, m_b, m_c);
            total += pass_58(&rng, states[58], m_a, m_b, m_c);
            total += pass_59(&rng, states[59], m_a, m_b, m_c);
            total += pass_60(&rng, states[60], m_a, m_b, m_c);
            total += pass_61(&rng, states[61], m_a, m_b, m_c);
            total += pass_62(&rng, states[62], m_a, m_b, m_c);
            total += pass_63(&rng, states[63], m_a, m_b, m_c);
            break;
        }
    }

    printf("%ld\n", total);
    return 0;
}
