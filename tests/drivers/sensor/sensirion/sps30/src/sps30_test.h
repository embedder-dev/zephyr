/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef SPS30_TEST_H_
#define SPS30_TEST_H_

/*
 * Load the test values into the emulator. The first call also checks that a
 * fetch before the first completed measurement returns -EAGAIN.
 */
void sps30_test_prepare(void);

#endif /* SPS30_TEST_H_ */
