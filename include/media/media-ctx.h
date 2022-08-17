/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Media ctx
 *
 * Copyright (C) 2022, The Chromium OS Authors. All rights reserved.
 */

#ifndef _MEDIA_CTX_H
#define _MEDIA_CTX_H

#include <linux/mutex.h>

/**
 * struct media_link_instance - Describes a media link instance
 *
 * @list: list of instance links in a media_ctx
 * @link: pointer to &struct media_link
 * @enabled: whether the link is enabled
 */
struct media_link_instance {
	struct list_head list;
	struct media_link *link;
	bool enabled;
};

/**
 * struct media_entity_instance - Describes a media entity instance
 *
 * @list: list of instance entities in a media_ctx
 * @entity: pointer to &struct media_entity
 * @pipe: pointer to &struct media_pipeline this entity belongs to
 */
struct media_entity_instance {
	struct list_head list;
	struct media_entity *entity;
	struct media_pipeline *pipe;
};

/**
 * struct media_ctx - Describes a media context.
 *
 * @mdev: pointer to &struct media_device
 * @instance_entities: list of instance entities
 * @instance_links: list of instance links
 */
struct media_ctx {
	struct media_device *mdev;
	struct list_head instance_entities;
	struct list_head instance_links;
};

/**
 * media_ctx_find_instance_link - Find the instance link corresponding to the
 * ctx and media_link. Caller must hold media_device->graph_mutex.
 *
 * @ctx: pointer to &struct media_ctx
 * @link: pointer to &struct media_link
 */
struct media_link_instance *
media_ctx_find_instance_link(struct media_ctx *ctx,
			     const struct media_link *link);

/**
 * media_ctx_find_instance_entity - Find the instance link corresponding to the
 * ctx and media_link. Caller must hold media_device->graph_mutex.
 *
 * @ctx: pointer to &struct media_ctx
 * @entity: pointer to struct media_entity
 */
struct media_entity_instance *
media_ctx_find_instance_entity(struct media_ctx *ctx,
			       const struct media_entity *entity);

/**
 * media_ctx_link_enabled - If the link is enabled in the given context.
 *
 * @ctx: pointer to &struct media_ctx
 * @link: pointer to &struct media_link
 */
bool media_ctx_link_enabled(struct media_ctx *ctx,
			    const struct media_link *link);

/**
 * media_ctx_link_enabled - Init a media_ctx for a media_device.
 *
 * @ctx: pointer to &struct media_ctx
 * @mdev: pointer to &struct media_device
 */
int media_ctx_init(struct media_ctx *ctx, struct media_device *mdev);

/**
 * media_ctx_free - Free the entity/link instances in the ctx.
 *
 * @ctx: pointer to &struct media_ctx
 */
void media_ctx_free(struct media_ctx *ctx);

#endif
