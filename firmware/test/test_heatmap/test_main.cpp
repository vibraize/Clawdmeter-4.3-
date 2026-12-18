#include <unity.h>
#include <string.h>
#include <string>
#include "heatmap.h"

void setUp(void) {}
void tearDown(void) {}

static void test_is_write(void) {
    TEST_ASSERT_TRUE(heatmap_is_write("{\"hm\":\"0\",\"hd\":1}"));
    TEST_ASSERT_TRUE(heatmap_is_write(" { \"hm\":\"\"}"));
    TEST_ASSERT_FALSE(heatmap_is_write("{\"s\":42,\"hm\":\"0\"}"));   // a usage payload
    TEST_ASSERT_FALSE(heatmap_is_write("{\"hmx\":1}"));
    TEST_ASSERT_FALSE(heatmap_is_write(""));
    TEST_ASSERT_FALSE(heatmap_is_write(nullptr));
}

static void test_parse(void) {
    Heatmap h = {};
    TEST_ASSERT_TRUE(heatmap_parse(
        "{\"hm\":\"0129\",\"hd\":20805,\"ha\":3,\"hs\":2,\"hb\":14,\"hl\":\"Wed 12 Nov\\u00e9xxxxxxxxxxxx\"}", &h));
    TEST_ASSERT_TRUE(h.valid);
    TEST_ASSERT_EQUAL_UINT8(4, h.n);
    TEST_ASSERT_EQUAL_UINT8(0, h.level[0]);
    TEST_ASSERT_EQUAL_UINT8(2, h.level[2]);
    TEST_ASSERT_EQUAL_UINT8(0, h.level[3]);              // '9' is out of range
    TEST_ASSERT_EQUAL_INT32(20805, h.last_day);
    TEST_ASSERT_EQUAL_UINT16(3, h.active_days);
    TEST_ASSERT_EQUAL_UINT16(2, h.streak);
    TEST_ASSERT_EQUAL_UINT16(14, h.best_pct);
    TEST_ASSERT_EQUAL_STRING("Wed 12 Novxxxxx", h.best_label);   // ASCII only, 15 bytes

    Heatmap keep = h;
    TEST_ASSERT_FALSE(heatmap_parse("{\"hm\":\"\",\"hd\":1}", &h));
    TEST_ASSERT_FALSE(heatmap_parse("{\"hm\":\"01\"}", &h));
    TEST_ASSERT_FALSE(heatmap_parse("{\"hm\":", &h));
    TEST_ASSERT_EQUAL_MEMORY(&keep, &h, sizeof h);       // untouched on failure
}

static void test_parse_keeps_the_newest_days(void) {
    std::string hm(HEAT_DAYS + 10, '1');
    hm.back() = '4';
    std::string json = "{\"hm\":\"" + hm + "\",\"hd\":20805}";
    Heatmap h = {};
    TEST_ASSERT_TRUE(heatmap_parse(json.c_str(), &h));
    TEST_ASSERT_EQUAL_UINT8(HEAT_DAYS, h.n);
    TEST_ASSERT_EQUAL_UINT8(4, h.level[HEAT_DAYS - 1]);
}

static void test_calendar(void) {
    int y, m, d;
    heat_civil(20805, &y, &m, &d);
    TEST_ASSERT_EQUAL(2026, y); TEST_ASSERT_EQUAL(12, m); TEST_ASSERT_EQUAL(18, d);
    heat_civil(11016, &y, &m, &d);
    TEST_ASSERT_EQUAL(2000, y); TEST_ASSERT_EQUAL(2, m); TEST_ASSERT_EQUAL(29, d);
    heat_civil(-1, &y, &m, &d);
    TEST_ASSERT_EQUAL(1969, y); TEST_ASSERT_EQUAL(12, m); TEST_ASSERT_EQUAL(31, d);
    TEST_ASSERT_EQUAL(4, heat_weekday(20805));   // Friday
    TEST_ASSERT_EQUAL(2, heat_weekday(20635));   // Wednesday 1 Jul 2026
    TEST_ASSERT_EQUAL(2, heat_weekday(-1));      // Wednesday 31 Dec 1969
}

static void test_cells(void) {
    Heatmap h = {};
    h.n = HEAT_DAYS;
    h.last_day = 20805;   // Friday: the last column holds Mon..Fri
    int col, row;
    TEST_ASSERT_TRUE(heat_cell(&h, HEAT_DAYS - 1, &col, &row));
    TEST_ASSERT_EQUAL(HEAT_WEEKS - 1, col); TEST_ASSERT_EQUAL(4, row);
    TEST_ASSERT_TRUE(heat_cell(&h, HEAT_DAYS - 5, &col, &row));   // that Monday
    TEST_ASSERT_EQUAL(HEAT_WEEKS - 1, col); TEST_ASSERT_EQUAL(0, row);
    TEST_ASSERT_TRUE(heat_cell(&h, HEAT_DAYS - 6, &col, &row));   // the Sunday before
    TEST_ASSERT_EQUAL(HEAT_WEEKS - 2, col); TEST_ASSERT_EQUAL(6, row);
    // 182 days ending on a Friday reach back past the first column's Monday.
    TEST_ASSERT_FALSE(heat_cell(&h, 0, &col, &row));
    TEST_ASSERT_TRUE(heat_cell(&h, 2, &col, &row));
    TEST_ASSERT_EQUAL(0, col); TEST_ASSERT_EQUAL(0, row);
    TEST_ASSERT_FALSE(heat_cell(&h, HEAT_DAYS, &col, &row));
}

static void test_month_cols(void) {
    uint8_t m[HEAT_WEEKS];
    heat_month_cols(20805, m);
    const uint8_t want[HEAT_WEEKS] = {0,7,0,0,0,8,0,0,0,0,9,0,0,0,10,0,0,0,11,0,0,0,0,12,0,0};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(want, m, HEAT_WEEKS);
    // Wed 30 Sep: Thu 1 Oct is in the last column but not drawn, so no "Oct".
    heat_month_cols(20726, m);
    TEST_ASSERT_EQUAL_UINT8(0, m[HEAT_WEEKS - 1]);
}

static void test_equal(void) {
    Heatmap a, b;
    memset(&a, 0xAA, sizeof a);   // padding and unused levels differ
    memset(&b, 0x55, sizeof b);
    TEST_ASSERT_TRUE(heatmap_parse("{\"hm\":\"0123\",\"hd\":20805,\"hl\":\"x\"}", &a));
    TEST_ASSERT_TRUE(heatmap_parse("{\"hm\":\"0123\",\"hd\":20805,\"hl\":\"x\"}", &b));
    TEST_ASSERT_TRUE(heatmap_equal(&a, &b));
    b.level[3] = 4;
    TEST_ASSERT_FALSE(heatmap_equal(&a, &b));
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_is_write);
    RUN_TEST(test_parse);
    RUN_TEST(test_parse_keeps_the_newest_days);
    RUN_TEST(test_calendar);
    RUN_TEST(test_cells);
    RUN_TEST(test_month_cols);
    RUN_TEST(test_equal);
    return UNITY_END();
}
