#include "test.h"

char *big_add(const char *a, const char *b, char *out);
char *big_mul(const char *a, const char *b, char *out);

/* Expected values below were computed with Python's arbitrary-precision ints. */
static const char A1[] =
    "4170134051746049152212057283214558487880757347608450122020101370838963"
    "9014403302413324047867511513929446093720608022888295763632139259341386"
    "6584452493011564686419171160344928972062671549148735950800992564780577"
    "1276352473521430926361240298372003590313870812414529573467416555112356"
    "01710141888863304773";
static const char B1[] =
    "1308873619451541930008335905894535303421795945006251558097656872595190"
    "2594462005449550816666004960434217513292077324431433209521390443181929"
    "4689203921569990897283248468890693234187980367795270718725209344783655"
    "1515886080757794532505196476714868917785";
static const char A1_PLUS_B1[] =
    "4170134051746049152212057283214558487880757347608463210756295886258263"
    "9847993891866854390047106014554601903486295282407321708252193754849553"
    "3184948536433316015626903603488249924201715867341682842840208264689549"
    "9601199362590754345159277077899075462834805290780044732328224133057681"
    "06906618603732222558";
static const char A1_TIMES_B1[] =
    "5458178449906975000926570020803995515599298493693985862529092879457649"
    "2452058562732656913640604695383140000800928778239282563852748935274774"
    "7379117136736713706953460122117173745826083459338135059471799436416113"
    "1815098587967112551439905562342395157397738375082931018482172049474005"
    "0902173793807173232232751008896454388882197420556089659913567507139322"
    "3413919802227721584837551786513372453032549602786697770225939299699035"
    "5115494617691091035282208376960166767423388902535023434652652579333580"
    "23741895552177454427174023423645318880384086374873135087805";
static const char FACT50[] =
    "30414093201713378043612608166064768844377641568960512000000000000";
static const char TWO_128[] = "340282366920938463463374607431768211456";
static const char TWO_256[] =
    "1157920892373161954235709850086879078532699846656405640394575840079131"
    "29639936";

#define MAXOUT 4100
#define GUARD 16
#define CANARY '\x5a'
static char area[MAXOUT + GUARD];

/* Gives the function exactly the documented number of bytes, followed by
   canary bytes that must survive. */
static char *slot(size_t need)
{
    char *out = area + (MAXOUT - need);
    memset(area, CANARY, sizeof area);
    return out;
}
static int guards_ok(void)
{
    size_t i;
    for (i = MAXOUT; i < MAXOUT + GUARD; i++)
        if (area[i] != CANARY) return 0;
    return 1;
}

static size_t max_sz(size_t x, size_t y) { return x > y ? x : y; }

#define EXPECT_ADD(a, b, want)                                              \
    do {                                                                    \
        char *o_ = slot(max_sz(strlen(a), strlen(b)) + 2);                  \
        char *r_ = big_add(a, b, o_);                                       \
        CHECK_MSG(r_ == o_, "big_add must return out");                     \
        CHECK_MSG(guards_ok(), "big_add wrote past the end of out");        \
        CHECK_STR(o_, want);                                                \
    } while (0)

#define EXPECT_MUL(a, b, want)                                              \
    do {                                                                    \
        char *o_ = slot(strlen(a) + strlen(b) + 1);                         \
        char *r_ = big_mul(a, b, o_);                                       \
        CHECK_MSG(r_ == o_, "big_mul must return out");                     \
        CHECK_MSG(guards_ok(), "big_mul wrote past the end of out");        \
        CHECK_STR(o_, want);                                                \
    } while (0)

static void t_add_carry(void)   { EXPECT_ADD("999", "1", "1000"); EXPECT_ADD("1", "999", "1000"); }
static void t_add_leading(void) { EXPECT_ADD("0042", "8", "50"); }
static void t_mul_small(void)   { EXPECT_MUL("12", "34", "408"); EXPECT_MUL("99", "99", "9801"); }
static void t_mul_zero(void)    { EXPECT_MUL("123456789", "0", "0"); EXPECT_MUL("0", "5", "0"); }

static void t_add_zero(void)
{
    EXPECT_ADD("0", "000", "0");
    EXPECT_ADD("0000", "0", "0");
    EXPECT_ADD("0", "0", "0");
}
static void t_mul_leading(void)
{
    EXPECT_MUL("0010", "0010", "100");
    EXPECT_MUL("000", "0000000", "0");
    EXPECT_MUL("0001", "0000000000000000000000000000000000000000007", "7");
}
static void t_single_digits(void)
{
    int x, y;
    char a[2] = {0}, b[2] = {0}, want[4];
    for (x = 0; x < 10; x++)
        for (y = 0; y < 10; y++) {
            a[0] = (char)('0' + x); b[0] = (char)('0' + y);
            snprintf(want, sizeof want, "%d", x + y);
            EXPECT_ADD(a, b, want);
            snprintf(want, sizeof want, "%d", x * y);
            EXPECT_MUL(a, b, want);
        }
}
static void t_u64(void)
{
    EXPECT_ADD("18446744073709551615", "1", "18446744073709551616");
    EXPECT_MUL("18446744073709551616", "18446744073709551616", TWO_128);
    EXPECT_MUL(TWO_128, TWO_128, TWO_256);
}
static void t_nines(void)
{
    /* (10^400 - 1)^2 = 99...9800...01 */
    static char n9[401], want[801];
    memset(n9, '9', 400); n9[400] = 0;
    memset(want, '9', 399); want[399] = '8';
    memset(want + 400, '0', 399); want[799] = '1'; want[800] = 0;
    EXPECT_MUL(n9, n9, want);
    {
        static char w2[402];
        w2[0] = '1'; memset(w2 + 1, '9', 399); w2[400] = '8'; w2[401] = 0;
        EXPECT_ADD(n9, n9, w2);
    }
}
static void t_big_random(void)
{
    EXPECT_ADD(A1, B1, A1_PLUS_B1);
    EXPECT_ADD(B1, A1, A1_PLUS_B1);
    EXPECT_MUL(A1, B1, A1_TIMES_B1);
    EXPECT_MUL(B1, A1, A1_TIMES_B1);
}
static void t_factorial(void)
{
    static char acc[200], tmp[200];
    char k[4];
    int i;
    strcpy(acc, "1");
    for (i = 2; i <= 50; i++) {
        snprintf(k, sizeof k, "%d", i);
        CHECK(big_mul(acc, k, tmp) == tmp);
        strcpy(acc, tmp);
    }
    CHECK_STR(acc, FACT50);
}
static void t_max_len(void)
{
    /* 1000-digit inputs: 10^999 * 10^999 = 10^1998, and 10^999 + (10^999 - 1). */
    static char p[1001], q[1001], want[2000];
    p[0] = '1'; memset(p + 1, '0', 999); p[1000] = 0;
    memset(want, '0', 1999); want[0] = '1'; want[1999] = 0;
    EXPECT_MUL(p, p, want);
    memset(q, '9', 999); q[999] = 0;
    want[0] = '1'; memset(want + 1, '9', 999); want[1000] = 0;
    EXPECT_ADD(p, q, want);
}
static void t_power_of_ten(void)
{
    EXPECT_MUL("1000000", "1000000000", "1000000000000000");
    EXPECT_ADD("1000000000000", "0000000000001", "1000000000001");
}

TESTS {
    VISIBLE("999 + 1", t_add_carry),
    VISIBLE("0042 + 8", t_add_leading),
    VISIBLE("12 * 34 and 99 * 99", t_mul_small),
    VISIBLE("multiply by zero", t_mul_zero),
    HIDDEN("sum of zeros with leading zeros", t_add_zero),
    HIDDEN("product with leading zeros in inputs", t_mul_leading),
    HIDDEN("all single-digit pairs", t_single_digits),
    HIDDEN("past 64 bits: 2^64 squared, 2^128 squared", t_u64),
    HIDDEN("400 nines squared", t_nines),
    HIDDEN("300-digit by 250-digit", t_big_random),
    HIDDEN("50! by repeated multiplication", t_factorial),
    HIDDEN("1000-digit inputs", t_max_len),
    HIDDEN("powers of ten", t_power_of_ten),
} END_TESTS
