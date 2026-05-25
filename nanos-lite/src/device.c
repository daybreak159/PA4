#include "common.h"
#include "proc.h"

#define NAME(key) [_KEY_##key] = #key,

static const char* keyname[256] __attribute__((used)) = {[_KEY_NONE] = "NONE", _KEYS(NAME)};

size_t events_read(void* buf, size_t len)
{
    static char   event[32];
    static size_t event_len = 0;
    static size_t event_pos = 0;

    if (len == 0) { return 0; }

    if (event_pos == event_len)
    {
        int key = _read_key();
        if (key != _KEY_NONE)
        {
            bool is_keydown = (key & 0x8000) != 0;
            key &= ~0x8000;
            if (is_keydown && key == _KEY_F12)
            {
                switch_current_game();
                Log("KEY DOWN: F12, switch current game");
            }
            snprintf(event, sizeof(event), "k%c %s\n", is_keydown ? 'd' : 'u', keyname[key]);
            event_len = strlen(event);
        }
        else
        {
            snprintf(event, sizeof(event), "t %u\n", (unsigned)_uptime());
            event_len = strlen(event);
        }
        event_pos = 0;
    }

    size_t nread = event_len - event_pos;
    if (nread > len) { nread = len; }
    memcpy(buf, event + event_pos, nread);
    event_pos += nread;
    return nread;
}

static char dispinfo[128] __attribute__((used));

size_t dispinfo_filesz() { return strlen(dispinfo); }

void dispinfo_read(void* buf, off_t offset, size_t len)
{
    memcpy(buf, dispinfo + offset, len);
}

void fb_write(const void* buf, off_t offset, size_t len)
{
    const uint32_t* pixels = buf;
    int             pos    = offset / sizeof(uint32_t);
    int             count  = len / sizeof(uint32_t);

    while (count > 0)
    {
        int x = pos % _screen.width;
        int y = pos / _screen.width;
        int w = _screen.width - x;
        if (w > count) { w = count; }

        _draw_rect(pixels, x, y, w, 1);
        pixels += w;
        pos += w;
        count -= w;
    }
}

void init_device()
{
    _ioe_init();

    int n = snprintf(dispinfo, sizeof(dispinfo), "WIDTH:%d\nHEIGHT:%d\n", _screen.width, _screen.height);
    assert(n > 0 && n < (int)sizeof(dispinfo));
}
