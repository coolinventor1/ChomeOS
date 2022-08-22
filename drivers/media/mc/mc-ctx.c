/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Media ctx
 *
 * Copyright (C) 2022, The Chromium OS Authors. All rights reserved.
 */

#include <linux/file.h>
#include <linux/media.h>
#include <media/media-ctx.h>
#include <media/media-device.h>
#include <media/v4l2-fh.h>
#include <media/v4l2-subdev.h>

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

static int media_ctx_add_v4l2_fh(struct file *file, struct media_ctx *ctx)
{
	struct v4l2_fh *fh = file->private_data;
	struct media_entity *entity;

	if  (!fh || !fh->vdev || !ctx)
		return -EINVAL;

	entity = &fh->vdev->entity;
	if (entity->obj_type != MEDIA_ENTITY_TYPE_VIDEO_DEVICE)
		return -EINVAL;

	fh->media_ctx = ctx;
	if (entity->flags & MEDIA_ENT_FL_MULTI_INSTANCE) {
		struct media_entity_instance *instance =
			media_ctx_find_instance_entity(ctx, entity);

		if (!instance)
			return -EINVAL;

		instance->fh_ptr.video_fh = fh;
	}

	return 0;
}

static int media_ctx_add_subdev_fh(struct file *file, struct media_ctx *ctx)
{
	struct v4l2_subdev_fh *fh = to_v4l2_subdev_fh(file->private_data);
	struct media_entity *entity;

	if  (!fh || !fh->subdev || !ctx)
		return -EINVAL;

	entity = &fh->subdev->entity;
	if (entity->obj_type != MEDIA_ENTITY_TYPE_V4L2_SUBDEV)
		return -EINVAL;

	fh->vfh.media_ctx = ctx;
	if (entity->flags | MEDIA_ENT_FL_MULTI_INSTANCE) {
		struct media_entity_instance *instance =
			media_ctx_find_instance_entity(ctx, entity);

		if (!instance)
			return -EINVAL;

		instance->fh_ptr.subdev_fh = fh;
	}

	return 0;
}

int media_ctx_add_entity_fd(struct media_ctx *ctx,
			    struct media_entity_fd_desc *fd_desc)
{
	struct fd f;

	f = fdget(fd_desc->fd);
	if (!f.file)
		return -EINVAL;

	switch (fd_desc->type) {
	case MEDIA_ENTITY_TYPE_VIDEO_DEVICE:
		return media_ctx_add_v4l2_fh(f.file, ctx);
	case MEDIA_ENTITY_TYPE_V4L2_SUBDEV:
		return media_ctx_add_subdev_fh(f.file, ctx);
	default:
		return -EINVAL;
	}
}
EXPORT_SYMBOL_GPL(media_ctx_add_entity_fd);
