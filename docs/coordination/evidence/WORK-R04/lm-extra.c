#define main lm_author_main
#include "test.c"
#undef main

int main(void) {
    uint8_t fixture[89];
    memcpy(fixture, g1, sizeof fixture);
    fixture[87] = 0; /* title points to a nonzero offset containing an empty string */
    mem input = {fixture, sizeof fixture, 0};
    index_t index = make(&input, 100000);
    status result = open_index(&index);
    printf("empty title at nonzero offset: result=%s expected=BAD\n",
           result == OK ? "OK" : result == BAD ? "BAD" : "OTHER");
    return 0;
}
