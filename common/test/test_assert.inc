#include <wchar.h>  // required for wchar_t
#include <assert.h>  // required for assert()
#include <math.h>
#include <stdio.h>

/**
 * Asserts that two values are equal via {@code ==} operator.
 *
 * @param formatConst
 *        printf-style format string for {@code leftValue} and {@code rightValue}
 *        Ex: "%d"
 *
 * @param leftDesc
 *        description for left-hand-side value in equals comparison
 *        Ex: "cmp"
 *
 * @param leftValue
 *        left-hand-side value in equals comparison
 *
 * @param rightDesc
 *        description for right-hand-side value in equals comparison
 *        Ex: "cmp"
 *
 * @param rightValue
 *        right-hand-side value in equals comparison
 */
#define AssertEqual(/* char * */ formatConst,  \
                    /* char * */ leftDesc,     \
                    /* (any)  */ leftValue,    \
                    /* char * */ rightDesc,    \
                    /* (any)  */ rightValue)   \
    do { \
        if (!(leftValue == rightValue)) \
        { \
            char buf[1024] = {0}; \
            snprintf(buf, sizeof(buf), "%s[%s] != %s[%s]\r\n", leftDesc, formatConst, rightDesc, formatConst); \
            printf(buf, leftValue, rightValue); \
            assert(leftValue == rightValue); \
        } \
    } while(0)

/**
 * Asserts that two double values are equal via {@code ==} operator.
 *
 * @param valueFormat
 *        printf-style format string for {@code leftValue} and {@code rightValue}
 *        Ex: {@code "%.17f"}
 *
 * @param leftDesc
 *        description for left-hand-side value in equals comparison
 *        Ex: {@code "actual"}
 *
 * @param leftValue
 *        left-hand-side value in equals comparison
 *
 * @param rightDesc
 *        description for right-hand-side value in equals comparison
 *        Ex: {@code "expected"}
 *
 * @param rightValue
 *        right-hand-side value in equals comparison
 *
 * @param relativeTolerance
 *        Ex: 1e-12 (very strict) or 1e-9 (strict)
 *
 * @param absoluteTolerance
 *        Ex: 1e-15 (very strict) or 1e-12 (strict)
 */
// The idea for this function comes from ChatGPT.
void
AssertDoubleEqual(const char   *valFormat,
                  const char   *leftDesc,
                  const double  leftVal,
                  const char   *rightDesc,
                  const double  rightVal,
                  const double  relativeTolerance,
                  const double  absoluteTolerance)
{
    assert(NULL != valFormat);
    assert('\0' != valFormat[0]);
    assert(NULL != leftDesc);
    assert('\0' != leftDesc[0]);
    assert(NULL != rightDesc);
    assert('\0' != rightDesc[0]);
    assert(relativeTolerance > 0.0);
    assert(absoluteTolerance > 0.0);

    if (leftVal == rightVal)
    {
        return;
    }

    if (!isfinite(leftVal))
    {
        char buf[1024] = {0};
        snprintf(buf, sizeof(buf), "%s:%s is not finite\n", leftDesc, valFormat);
        printf(buf, leftVal);
        assert(false);
    }

    if (!isfinite(rightVal))
    {
        char buf[1024] = {0};
        snprintf(buf, sizeof(buf), "%s:%s is not finite\n", rightDesc, valFormat);
        printf(buf, rightVal);
        assert(false);
    }

    const double diff      = fabs(leftVal - rightVal);
    const double maxAbsVal = fmax(fabs(leftVal), fabs(rightVal));
    const double diff2     = fmax(relativeTolerance * maxAbsVal, absoluteTolerance);
    if (diff > diff2)
    {
        char buf[1024] = {0};
        snprintf(buf, sizeof(buf), "%s:%s != %s:%s\n", leftDesc, valFormat, rightDesc, valFormat);
        printf(buf, leftVal, rightVal);
        assert(false);
    }
}

/**
 * Asserts that two values are less than via {@code <} operator.
 *
 * @param formatConst
 *        printf-style format string for {@code leftValue} and {@code rightValue}
 *        Ex: "%d"
 *
 * @param leftDesc
 *        description for left-hand-side value in equals comparison
 *        Ex: "cmp"
 *
 * @param leftValue
 *        left-hand-side value in equals comparison
 *
 * @param rightDesc
 *        description for right-hand-side value in equals comparison
 *        Ex: "cmp"
 *
 * @param rightValue
 *        right-hand-side value in equals comparison
 */
#define AssertLess(/* char * */ formatConst,  \
                   /* char * */ leftDesc,     \
                   /* (any)  */ leftValue,    \
                   /* char * */ rightDesc,    \
                   /* (any)  */ rightValue)   \
    do { \
        if (!(leftValue < rightValue)) \
        { \
            char buf[1024] = {0}; \
            snprintf(buf, sizeof(buf), "%s[%s] >= %s[%s]\r\n", leftDesc, formatConst, rightDesc, formatConst); \
            printf(buf, leftValue, rightValue); \
            assert(leftValue < rightValue); \
        } \
    } while(0)

/**
 * Asserts that two values are greater than via {@code >} operator.
 *
 * @param formatConst
 *        printf-style format string for {@code leftValue} and {@code rightValue}
 *        Ex: "%d"
 *
 * @param leftDesc
 *        description for left-hand-side value in equals comparison
 *        Ex: "cmp"
 *
 * @param leftValue
 *        left-hand-side value in equals comparison
 *
 * @param rightDesc
 *        description for right-hand-side value in equals comparison
 *        Ex: "cmp"
 *
 * @param rightValue
 *        right-hand-side value in equals comparison
 */
#define AssertGreater(/* char * */ formatConst,  \
                      /* char * */ leftDesc,     \
                      /* (any)  */ leftValue,    \
                      /* char * */ rightDesc,    \
                      /* (any)  */ rightValue)   \
    do { \
        if (!(leftValue > rightValue)) \
        { \
            char buf[1024] = {0}; \
            snprintf(buf, sizeof(buf), "%s[%s] <= %s[%s]\r\n", leftDesc, formatConst, rightDesc, formatConst); \
            printf(buf, leftValue, rightValue); \
            assert(leftValue < rightValue); \
        } \
    } while(0)

