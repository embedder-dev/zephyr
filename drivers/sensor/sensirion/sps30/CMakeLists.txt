# Copyright The Zephyr Project Contributors
# SPDX-License-Identifier: Apache-2.0

zephyr_library()

zephyr_library_sources(sps30.c)
zephyr_library_sources_ifdef(CONFIG_SENSOR_ASYNC_API sps30_async.c sps30_decoder.c)
zephyr_library_sources_ifdef(CONFIG_EMUL sps30_emul.c)
