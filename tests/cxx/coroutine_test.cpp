#include "mini_coroutine.hpp"

#include <stdio.h>

namespace {
    class generator {
        public:
        struct promise_type {
            int value = 0;

            generator get_return_object() {
                return generator{
                    std::coroutine_handle<promise_type>::from_promise(*this)};
            }

            std::suspend_always initial_suspend() noexcept {
                return {};
            }

            std::suspend_always final_suspend() noexcept {
                return {};
            }

            void return_void() noexcept {}

            void unhandled_exception() noexcept {
                __builtin_abort();
            }

            std::suspend_always yield_value(int next) noexcept {
                value = next;

                return {};
            }
        };

        explicit generator(std::coroutine_handle<promise_type> handle)
            : _handle(handle) {}

        ~generator() {
            if (_handle)
                _handle.destroy();
        }

        generator(const generator&)            = delete;
        generator& operator=(const generator&) = delete;

        bool next() {
            _handle.resume();

            return !_handle.done();
        }

        int value() const {
            return _handle.promise().value;
        }

        private:
        std::coroutine_handle<promise_type> _handle{};
    };

    generator sequence() {
        co_yield 1;
        co_yield 2;
        co_yield 3;

        co_return;
    }
} // namespace

// A freestanding C++ `main` is not special, so the cross smoke build asks
// for C linkage to match crt0.
#ifdef ASTIA_CROSS_SMOKE
extern "C" int main() {
#else
int main() {
#endif
    int sum = 0;

    generator values = sequence();

    while (values.next()) {
        sum += values.value();
    }

    if (sum != 6) {
        printf("FAIL coroutine sum: %d\n", sum);

        return 1;
    }

    return 0;
}
