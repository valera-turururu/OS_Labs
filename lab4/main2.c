#include <dlfcn.h>
#include "io.h"

int main(void)
{
    const char *path[] = {"./lib1.so", "./lib2.so"};
    int i = 0;
    for (;;) {
        void *lib = dlopen(path[i], RTLD_NOW);
        if (!lib) {
            print_line(dlerror());
            return 1;
        }

        int (*gcd)(int, int) = dlsym(lib, "gcd");
        char *(*convert)(int) = dlsym(lib, "convert");
        if (!gcd || !convert) {
            print_line("Function not found");
            dlclose(lib);
            return 1;
        }

        int cmd, a, b;
        while ((cmd = command(&a, &b)) > 0) {
            if (cmd == 1) print_number(gcd(a, b));
            else print_line(convert(a));
        }

        dlclose(lib);
        if (cmd == -1) return 0;
        i = 1 - i;
    }
}
