/**
 * @file test_patterns.h
 * @brief LCD测试图案接口
 */

#ifndef TEST_PATTERNS_H
#define TEST_PATTERNS_H

#ifdef __cplusplus
extern "C" {
#endif

void test_checkerboard(void);
void test_gradient(void);
void test_vertical_stripes(void);
void test_horizontal_stripes(void);
void test_border(void);
void test_grid(void);
void test_text(void);
void test_full_black(void);
void test_full_white(void);

#ifdef __cplusplus
}
#endif

#endif // TEST_PATTERNS_H
