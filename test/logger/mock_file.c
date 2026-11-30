#include <stdio.h>
#include <string.h>

FILE *__real_fopen(const char *path, const char *mode);

FILE *__wrap_fopen(const char *path, const char *mode)
{
    if (strcmp(path, "/spiffs/log.txt") == 0)
    {
        return __real_fopen("test_data/log.txt", mode);
    }

    return __real_fopen(path, mode);
}
