#include "rockchip_drm_notify.h"

static RAW_NOTIFIER_HEAD(vblank_chain);
static DEFINE_MUTEX(vblank_lock);

/**
 * rockchip_drm_vblank_enable - Send Vblank enable event. Will only enable send
 * Vblank if there are 1 or fewer notifiers.
 */
void rockchip_drm_vblank_enable(void)
{
	mutex_lock(&vblank_lock);
	raw_notifier_call_chain(&vblank_chain, VBLANK_ENABLE, NULL);
	mutex_unlock(&vblank_lock);
}
EXPORT_SYMBOL_GPL(rockchip_drm_vblank_enable);

/**
 * rockchip_drm_vblank_disable - Send VBlank disable event.
 */
void rockchip_drm_vblank_disable(void)
{
	mutex_lock(&vblank_lock);
	raw_notifier_call_chain(&vblank_chain, VBLANK_DISABLE, NULL);
	mutex_unlock(&vblank_lock);
}
EXPORT_SYMBOL_GPL(rockchip_drm_vblank_disable);

/**
 * rockchip_drm_vblank_register_notifier - Add notifier to Vblank notifiers.
 *
 * Enable notifiers are called when we enable/disable vblank. This can be done
 * through rockchip_drm_vblank_enable/disable or when there is more than one
 * sync notifier. Must call rockchip_drm_vblank_lock before calling this.
 * @nb The notifier to add
 */
int rockchip_drm_vblank_register_notifier(struct notifier_block *nb)
{
	int ret = 0;

	if (!nb)
		return -EINVAL;

	ret = raw_notifier_chain_register(&vblank_chain, nb);
	return ret;
}
EXPORT_SYMBOL_GPL(rockchip_drm_vblank_register_notifier);

/**
 * rockchip_drm_vblank_unregister_notifier - Remove notifier from Vblank
 * notifiers.
 *
 * Must call rockchip_drm_vblank_lock before calling this.
 * @nb The notifier to remove.
 */
int rockchip_drm_vblank_unregister_notifier(struct notifier_block *nb)
{
	int ret = 0;

	if (!nb)
		return -EINVAL;

	ret = raw_notifier_chain_unregister(&vblank_chain, nb);
	return ret;
}
EXPORT_SYMBOL_GPL(rockchip_drm_vblank_unregister_notifier);
