// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright © 2019 Google Inc.
 */

#ifndef __DRM_PRIVACY_SCREEN_H__
#define __DRM_PRIVACY_SCREEN_H__

#ifdef CONFIG_ACPI
bool drm_privacy_screen_present(struct drm_connector *connector, u8 port);
void drm_privacy_screen_set_val(struct drm_connector *connector,
				enum drm_privacy_screen val);
enum drm_privacy_screen drm_privacy_screen_get_val(struct drm_connector *);
#else
static inline bool drm_privacy_screen_present(struct drm_connector *connector,
					      u8 port)
{
	return false;
}

void drm_privacy_screen_set_val(struct drm_connector *connector,
				enum drm_privacy_screen val){ }
enum drm_privacy_screen drm_privacy_screen_get_val(
					struct drm_connector *connector)
{
	return DRM_PRIVACY_SCREEN_DISABLED;
}
#endif /* CONFIG_ACPI */

#endif /* __DRM_PRIVACY_SCREEN_H__ */
