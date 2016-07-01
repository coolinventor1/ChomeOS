#ifndef __ROCKCHIP_DRM_PSR___
#define __ROCKCHIP_DRM_PSR___

void rockchip_drm_psr_flush(void);
int rockchip_drm_psr_enable(struct drm_crtc *crtc);
int rockchip_drm_psr_disable(struct drm_crtc *crtc);

int rockchip_drm_psr_register(struct drm_encoder *encoder,
			    int (*psr_set)(struct drm_encoder *, bool enable));
void rockchip_drm_psr_unregister(struct drm_encoder *encoder);

#endif /* __ROCKCHIP_DRM_PSR__ */
