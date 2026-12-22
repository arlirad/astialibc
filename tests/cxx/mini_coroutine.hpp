#pragma once

/*
 * Minimal freestanding <coroutine> surface for the Stage 1 smoke test.
 *
 * It is a test helper, not an installed header: libc++ provides the real
 * <coroutine> once the C++ subset lands.  Only the pieces a simple
 * generator needs are defined here.
 */

namespace std {
    template <typename Promise = void>
    struct coroutine_handle;

    template <>
    struct coroutine_handle<void> {
        coroutine_handle() = default;

        static coroutine_handle from_address(void* address) noexcept {
            coroutine_handle handle;

            handle._frame = address;

            return handle;
        }

        void* address() const noexcept {
            return _frame;
        }

        explicit operator bool() const noexcept {
            return _frame != nullptr;
        }

        void resume() const {
            __builtin_coro_resume(_frame);
        }

        void destroy() const {
            __builtin_coro_destroy(_frame);
        }

        bool done() const {
            return __builtin_coro_done(_frame);
        }

        protected:
        void* _frame = nullptr;
    };

    template <typename Promise>
    struct coroutine_handle {
        using promise_type = Promise;

        coroutine_handle() = default;

        static coroutine_handle from_address(void* address) noexcept {
            coroutine_handle handle;

            handle._frame = address;

            return handle;
        }

        static coroutine_handle from_promise(Promise& promise) noexcept {
            coroutine_handle handle;

            handle._frame = __builtin_coro_promise(&promise, alignof(Promise), true);

            return handle;
        }

        operator coroutine_handle<>() const noexcept {
            return coroutine_handle<>::from_address(_frame);
        }

        void* address() const noexcept {
            return _frame;
        }

        explicit operator bool() const noexcept {
            return _frame != nullptr;
        }

        void resume() const {
            __builtin_coro_resume(_frame);
        }

        void destroy() const {
            __builtin_coro_destroy(_frame);
        }

        bool done() const {
            return __builtin_coro_done(_frame);
        }

        Promise& promise() const noexcept {
            return *static_cast<Promise*>(
                __builtin_coro_promise(_frame, alignof(Promise), false));
        }

        private:
        void* _frame = nullptr;
    };

    template <typename...>
    struct coroutine_traits {};

    template <typename Result, typename... Arguments>
    struct coroutine_traits<Result, Arguments...> {
        using promise_type = typename Result::promise_type;
    };

    struct suspend_never {
        constexpr bool await_ready() const noexcept {
            return true;
        }

        constexpr void await_suspend(coroutine_handle<>) const noexcept {}

        constexpr void await_resume() const noexcept {}
    };

    struct suspend_always {
        constexpr bool await_ready() const noexcept {
            return false;
        }

        constexpr void await_suspend(coroutine_handle<>) const noexcept {}

        constexpr void await_resume() const noexcept {}
    };
} // namespace std
