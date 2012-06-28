/* arch/arm/plat-samsung/include/arbitrator.h
 *
 * Copyright (C) 2012 The Chromium OS Authors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * Bus arbitration using GPIOs
*/

#ifndef __ASM_ARCH_PLAT_SAMSUNG_ARBITRATOR_H
#define __ASM_ARCH_PLAT_SAMSUNG_ARBITRATOR_H

/*
 * Claim the bus for the given platform device
 *
 * You should hold a lock for device before calling this function.
 *
 * @param pdev	Platform device to claim
 * @return 0 if ok, -ve for error */
int exynos_arbitrator_claim(struct platform_device *pdev);

/*
 * Release the bus for the given platform device
 *
 * @param pdev	Platform device to release
 */
int exynos_arbitrator_release(struct platform_device *pdev);

#endif /* __ASM_ARCH_PLAT_SAMSUNG_ARBITRATOR_H */
