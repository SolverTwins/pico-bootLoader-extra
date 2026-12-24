/* for the host harness */
#include "emu.h"
#include "mm_internal.h"
void mm_poke(const char *dev, const char *space, u32 a, u32 v)
{
	if (*dev == ':') dev++;
	device_t *d = g_machine->m_root->subdevice(dev); cpu_device *c = d ? d->as_cpu() : nullptr; if (!c) { printf("poke: no CPU %s\n", dev); return; }
	address_space *s = c->m_space[!strcmp(space, "io") ? AS_IO : !strcmp(space, "data") ? AS_DATA : AS_PROGRAM]; if (s) s->write_byte(a, u8(v)); else printf("poke: no space %s\n", space);
}
void mm_save_share(const char *tag, const char *file)
{ memory_share *s = g_machine->m_root->memshare(tag); if (!s) return; if (FILE *f = fopen(file, "wb")) { fwrite(s->ptr(), 1, s->bytes(), f); fclose(f); } }
