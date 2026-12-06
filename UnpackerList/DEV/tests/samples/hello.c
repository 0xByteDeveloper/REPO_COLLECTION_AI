#include <stdio.h>
#include <string.h>
int main(int argc, char** argv) {
    char buf[64];
    strcpy(buf, "THANOS test binary");
    printf("Hello: %s, argc=%d\n", buf, argc);
    return 0;
}
