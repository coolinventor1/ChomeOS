#ifndef __LINUX_THROTTLER_H__
#define __LINUX_THROTTLER_H__

struct throttler;

extern struct throttler *dev_to_throttler(struct device *dev);
extern void throttler_set_level(struct throttler *thr, int level);

#endif /* __LINUX_THROTTLER_H__ */
