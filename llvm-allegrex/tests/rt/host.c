#include "../test.h"
#include <stdio.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

void write_text(char const * text, u32 size) { fwrite(text, 1, size, stdout); }

int main(void)
{
#ifdef _WIN32
    _setmode(1, _O_BINARY);
#endif
    test();
    text("end");
    return 0;
}
