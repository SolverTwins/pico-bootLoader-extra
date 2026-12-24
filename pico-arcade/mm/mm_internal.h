#ifndef MM_INTERNAL_H
#define MM_INTERNAL_H
#include "mm.h"
const char *mm_error();
void mm_mem_init(void *hot, u32 n, void *(*a)(uint32_t), void (*f)(void *));
void mm_mem_reset();
u32 mm_hot_left();
const char *mm_machine_start(const game_driver *drv, bool (*load)(const game_driver *));
void mm_machine_reset();
void mm_run_machine_frame();
void mm_ports_done();
void mm_ports_update(u32 pads);
void mm_promote();
void mm_strips();
void mm_palettes();
void *mm_hot_base();
void mm_views(address_map *map, address_space *sp);
inline cpu_device *mm_as_cpu(device_t *d) { return d->as_cpu(); }
memory_share *mm_find_share(const device_t *d, const char *tag);
extern timer_device *mm_scantimers;
extern const game_driver *g_driver;
extern mm_fmt_t mm_fmt;
extern int mm_rate;
extern u32 mm_hot_reserve;
#endif
