/*
 * Copyright (c) 2017 Intel Corporation.
 * Copyright (C) 2017 Google, Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#ifndef __IPU3_DMAMAP_H
#define __IPU3_DMAMAP_H

void *ipu3_dmamap_alloc(struct device *dev, size_t size,
			dma_addr_t *handle, struct vm_struct **area,
			gfp_t gfp);
void ipu3_dmamap_free(struct device *dev, size_t size, void *cpu_addr,
		      dma_addr_t handle, struct vm_struct *area);

int ipu3_dmamap_map_sg(struct device *dev, struct scatterlist *sgl,
		       int nents, enum dma_data_direction dir);
void ipu3_dmamap_unmap_sg(struct device *dev, struct scatterlist *sgl,
			  int nents, enum dma_data_direction dir);

#endif
