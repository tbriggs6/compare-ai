/*
 * Stub config_read/config_write for host tests.
 * Provides no-op write and zeroed config on read so config_init() runs defaults.
 */
#include <string.h>

/* Use same config_t as production; include path must have modules/config and stubs */
#include "config.h"

int config_read(config_t *config)
{
	memset(config, 0, sizeof(config_t));
	return 0;
}

int config_write(config_t *config)
{
	(void)config;
	return 0;
}
