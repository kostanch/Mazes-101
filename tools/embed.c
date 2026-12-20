/* Windows build helper. Emit the same arrays as tools/embed.py. */
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    for (int i = 1; i < argc; ++i) {
        const char *name = strrchr(argv[i], '/');
        name = name ? name + 1 : argv[i];
        FILE *input = fopen(argv[i], "rb");
        if (!input) { perror(argv[i]); return 1; }
        printf("static const unsigned char %.*s[] = {\n", (int)strcspn(name, "."), name);
        int c, col = 0;
        while ((c = fgetc(input)) != EOF) {
            printf("%d,", c);
            if (++col == 24) { putchar('\n'); col = 0; }
        }
        if (ferror(input)) { perror(argv[i]); fclose(input); return 1; }
        fclose(input);
        if (col) putchar('\n');
        puts("};");
    }
    return fflush(stdout) || ferror(stdout);
}
