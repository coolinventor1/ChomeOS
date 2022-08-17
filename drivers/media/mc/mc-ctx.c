/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Media ctx
 *
 * Copyright (C) 2022, The Chromium OS Authors. All rights reserved.
 */

#include <media/media-ctx.h>
#include <media/media-device.h>

static int __media_ctx_add_instance_entity(struct media_ctx *ctx,
					   struct media_entity *entity)
{
	struct media_entity_instance *instance;

	if (!(entity->flags & MEDIA_ENT_FL_MULTI_INSTANCE))
		return 0;

	instance = kzalloc(sizeof(*instance), GFP_KERNEL);
	if (!instance)
		return -ENOMEM;

	instance->entity = entity;

	list_add(&instance->list, &ctx->instance_entities);

	return 0;
}

static int __media_ctx_add_instance_link(struct media_ctx *ctx,
					 struct media_link *link)
{
	struct media_link_instance *instance;

	if (!(link->flags & MEDIA_LNK_FL_MULTI_INSTANCE))
		return 0;

	if (link->is_backlink)
		return 0;

	instance = kzalloc(sizeof(*instance), GFP_KERNEL);
	if (!instance)
		return -ENOMEM;

	instance->link = link;
	instance->enabled = link->flags & MEDIA_LNK_FL_ENABLED;

	list_add(&instance->list, &ctx->instance_links);

	return 0;
}

struct media_entity_instance *
media_ctx_find_instance_entity(struct media_ctx *ctx,
			       const struct media_entity *entity)
{
	struct media_entity_instance *instance = NULL;

	if (!(entity->flags & MEDIA_ENT_FL_MULTI_INSTANCE))
		return NULL;

	list_for_each_entry(instance, &ctx->instance_entities, list) {
		if (instance->entity == entity)
			break;
	}

	return instance;
}
EXPORT_SYMBOL_GPL(media_ctx_find_instance_entity);

struct media_link_instance *
media_ctx_find_instance_link(struct media_ctx *ctx,
			     const struct media_link *link)
{
	struct media_link_instance *instance = NULL;

	if (WARN_ON(!ctx || !(link->flags & MEDIA_LNK_FL_MULTI_INSTANCE)))
		return NULL;

	list_for_each_entry(instance, &ctx->instance_links, list) {
		if (instance->link == link)
			break;
	}

	return instance;
}
EXPORT_SYMBOL_GPL(media_ctx_find_instance_link);

bool media_ctx_link_enabled(struct media_ctx *ctx,
			    const struct media_link *link)
{
	struct media_link_instance *instance;

	if (!(link->flags & MEDIA_LNK_FL_MULTI_INSTANCE))
		return link->flags & MEDIA_LNK_FL_ENABLED;

	instance = media_ctx_find_instance_link(ctx, link);
	if (WARN_ON(!instance))
		return false;
	return instance->enabled;
}
EXPORT_SYMBOL_GPL(media_ctx_link_enabled);

int media_ctx_init(struct media_ctx *ctx, struct media_device *mdev)
{
	struct media_entity *entity;
	struct media_link *link;
	int ret = 0;

	ctx->mdev = mdev;

	INIT_LIST_HEAD(&ctx->instance_links);
	INIT_LIST_HEAD(&ctx->instance_entities);

	mutex_lock(&ctx->mdev->graph_mutex);
	media_device_for_each_entity(entity, ctx->mdev) {
		ret = __media_ctx_add_instance_entity(ctx, entity);
		if (ret)
			return -EINVAL;
	}
	media_device_for_each_link(link, ctx->mdev) {
		ret = __media_ctx_add_instance_link(ctx, link);
		if (ret)
			return -EINVAL;
	}
	mutex_unlock(&ctx->mdev->graph_mutex);

	return ret;
}
EXPORT_SYMBOL_GPL(media_ctx_init);

void media_ctx_free(struct media_ctx *ctx)
{
	struct media_link_instance *link, *templ;
	struct media_entity_instance *entity, *tempe;

	mutex_lock(&ctx->mdev->graph_mutex);
	list_for_each_entry_safe(entity, tempe, &ctx->instance_entities, list) {
		list_del(&entity->list);
		kfree(entity);
	}
	list_for_each_entry_safe(link, templ, &ctx->instance_links, list) {
		list_del(&link->list);
		kfree(link);
	}
	mutex_unlock(&ctx->mdev->graph_mutex);
}
EXPORT_SYMBOL_GPL(media_ctx_free);
