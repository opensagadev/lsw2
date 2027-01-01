// from matohero src/nu2api/nu3d/pc/nurndrstat.c
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/nurndr.h"

#include <string.h>

extern VARIPTR render_buffer;
extern VARIPTR render_buffer_end;
extern int render_buffer_current;
extern unsigned int render_buffer_a;
extern unsigned int render_buffer_size;
static unsigned int render_buffer_b;

void RenderBufferSelect(void) {
    switch (render_buffer_current) {
        case 0:
            render_buffer.intaddr = render_buffer_a;
            render_buffer_end.intaddr = render_buffer_a + render_buffer_size;
            break;
        case 1:
            render_buffer.intaddr = render_buffer_b;
            render_buffer_end.intaddr = render_buffer_b + render_buffer_size;
            break;
    }
    if ((render_buffer.intaddr & 0xf) != 0) {
        render_buffer.intaddr = (render_buffer.intaddr + 0xf) & 0xfffffff0;
    }
}

extern unsigned int render_buffer_used;
extern unsigned int render_buffer_peak;

void RenderBufferSwap(void) {
    switch (render_buffer_current) {
        case 0:
            render_buffer_used = (unsigned int)(render_buffer.intaddr - render_buffer_a);
            break;
        case 1:
            render_buffer_used = (unsigned int)(render_buffer.intaddr - render_buffer_b);
            break;
    }
    if (render_buffer_used > render_buffer_peak) {
        render_buffer_peak = render_buffer_used;
    }
    if (render_buffer_used > render_buffer_size) {
        NuError("Render stream buffer overflow.");
        for (;;) {
        }
    }
    render_buffer_current = (render_buffer_current + 1) % 2;
    RenderBufferSelect();
}

/* Makes the two halves of the item buffer (from buff when it is given, 32-byte aligned, else
 * from the heap), clears them and selects the first. */
void NuRndrStreamInit(int streambuffersize, VARIPTR *buff) {
    unsigned int b;

    if (buff == NULL) {
        render_buffer_a = (unsigned int)NuMemAllocFn(streambuffersize, ".\\pc\\nustream.c", 0x6a);
        b = (unsigned int)NuMemAllocFn(streambuffersize, ".\\pc\\nustream.c", 0x6b);
    } else {
        render_buffer_a = (buff->intaddr + 0x1f) & ~0x1f;
        b = (render_buffer_a + streambuffersize + 0x1f) & ~0x1f;
        buff->intaddr = ((render_buffer_a + streambuffersize + 0x1f) & ~0x1f) + streambuffersize;
    }
    memset((void *)render_buffer_a, 0, streambuffersize);
    render_buffer_b = b;
    memset((void *)b, 0, streambuffersize);
    render_buffer_size = streambuffersize;
    render_buffer_current = 0;
    RenderBufferSelect();
}
