#ifndef __LIST_TEST_H__
#define __LIST_TEST_H__

#ifdef __cplusplus
extern "C" {
#endif

#define zassert_true(cond, str, ...) ASSERT(cond, #cond " is false" str,  ##__VA_ARGS__)
#define zassert_false(cond, str, ...) ASSERT(!(cond), #cond " is true " str, ##__VA_ARGS__)
#define zassert_equal(a, b, str, ...) ASSERT((a) == (b), #a " not equal to " #b str, ##__VA_ARGS__)

void dlist_api_test(void);

#ifdef __cplusplus
}
#endif


#endif /* __LIST_TEST_H__ */
