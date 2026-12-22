#include <stdio.h>

namespace {
    int failures = 0;

    void check(bool condition, const char* text, int line) {
        if (condition)
            return;

        printf("FAIL %s:%d: %s\n", __FILE__, line, text);

        ++failures;
    }

#define CHECK(condition) check((condition), #condition, __LINE__)

    struct counted {
        counted() {
            ++alive;
        }

        ~counted() {
            --alive;
        }

        static int alive;
    };

    int counted::alive = 0;

    counted& singleton() {
        static counted value;

        return value;
    }
} // namespace

int main() {
    int* single = new int(7);

    CHECK(*single == 7);

    delete single;

    int* array = new int[4];

    for (int index = 0; index < 4; ++index) {
        array[index] = index;
    }

    CHECK(array[3] == 3);

    delete[] array;

    CHECK(counted::alive == 0);

    counted& first  = singleton();
    counted& second = singleton();

    CHECK(&first == &second);
    CHECK(counted::alive == 1);

    return failures == 0 ? 0 : 1;
}
